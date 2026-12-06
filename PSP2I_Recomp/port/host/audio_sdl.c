#include "audio_sdl.h"
#include "atrac_at3.h"
#include "duck.h"

#include <psprecomp/hle.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AUDIO_RATE     44100
#define AUDIO_CHANNELS 8

static FILE    *g_wav;
static uint32_t g_wav_bytes;

#define HOLD_MS 500
static float g_master = 1.0f;
static float g_gain   = 1.0f;

void audio_set_master(float v) { g_master = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

static volatile int g_att_on;
static float g_att[3] = { 1.0f, 1.0f, 1.0f };
static int   g_ducked = -1;

static float db_gain(int db) { return db >= 0 ? 1.0f : powf(10.0f, (float)db / 20.0f); }

void audio_set_attenuation(int on, int effects_db, int voice_db, int music_db) {
    g_att[0] = db_gain(effects_db);
    g_att[1] = db_gain(voice_db);
    g_att[2] = db_gain(music_db);
    g_att_on = on;
    g_ducked = -1;
    if (on) duck_start(); else duck_stop();
}

static void duck_update(void) {
    if (!g_att_on) return;
    const int d = duck_others_heard_within(HOLD_MS);
    if (d == g_ducked) return;
    g_ducked = d;
    psp_sas_set_duck(PSP_SAS_EFFECT, d ? g_att[0] : 1.0f);
    psp_sas_set_duck(PSP_SAS_VOICE, d ? g_att[1] : 1.0f);
    atrac_at3_set_duck(d ? g_att[2] : 1.0f);
}

static void apply_gain(const int16_t *in, int16_t *out, uint32_t frames) {
    const float target = g_master;
    const float down = 1.0f / (0.15f * AUDIO_RATE), up = 1.0f / (0.5f * AUDIO_RATE);
    float g = g_gain;
    for (uint32_t i = 0; i < frames; i++) {
        if (g > target) { g -= down; if (g < target) g = target; }
        else if (g < target) { g += up; if (g > target) g = target; }
        for (int c = 0; c < 2; c++) {
            const float v = (float)in[i * 2 + c] * g;
            out[i * 2 + c] = (int16_t)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : (int)v);
        }
    }
    g_gain = g;
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

static struct {
    MMRESULT (WINAPI *waveOutOpen)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
    MMRESULT (WINAPI *waveOutPrepareHeader)(HWAVEOUT, LPWAVEHDR, UINT);
    MMRESULT (WINAPI *waveOutUnprepareHeader)(HWAVEOUT, LPWAVEHDR, UINT);
    MMRESULT (WINAPI *waveOutWrite)(HWAVEOUT, LPWAVEHDR, UINT);
    MMRESULT (WINAPI *waveOutReset)(HWAVEOUT);
    MMRESULT (WINAPI *waveOutClose)(HWAVEOUT);
} W;

#define RING_FRAMES  262144
#define RING_MASK    (RING_FRAMES - 1)
#define PUMP_FRAMES  512
#define PUMP_BUFS    6

typedef struct {
    HWAVEOUT          hwo;
    int16_t           ring[RING_FRAMES * 2];
    volatile uint32_t wr;
    volatile uint32_t rd;
    int16_t           last_l, last_r;
    int               started;
    int               cur;
    WAVEHDR           hdr[PUMP_BUFS];
    int16_t           buf[PUMP_BUFS][PUMP_FRAMES * 2];
} ch_pump;

static HMODULE       g_winmm;
static int           g_winmm_ok;
static HANDLE        g_thread;
static volatile LONG g_run;
static ch_pump       g_ch[AUDIO_CHANNELS];

static int winmm_load(void) {
    g_winmm = LoadLibraryA("winmm.dll");
    if (!g_winmm) return -1;
#define GET(f) do { *(FARPROC *)&W.f = GetProcAddress(g_winmm, #f); if (!W.f) return -1; } while (0)
    GET(waveOutOpen);
    GET(waveOutPrepareHeader);
    GET(waveOutUnprepareHeader);
    GET(waveOutWrite);
    GET(waveOutReset);
    GET(waveOutClose);
#undef GET
    return 0;
}

static DWORD WINAPI audio_pump(LPVOID unused) {
    (void)unused;
    while (g_run) {
        int did_work = 0;
        for (int ch = 0; ch < AUDIO_CHANNELS; ch++) {
            ch_pump *c = &g_ch[ch];
            if (!c->hwo) continue;
            WAVEHDR *h = &c->hdr[c->cur];
            if (!(h->dwFlags & WHDR_DONE)) continue;
            uint32_t avail = c->wr - c->rd;
            if (!c->started) {
                if (avail < PUMP_FRAMES * 2) continue;
                c->started = 1;
            }
            if (avail == 0 && c->last_l == 0 && c->last_r == 0) { continue; }
            if (h->dwFlags & WHDR_PREPARED) W.waveOutUnprepareHeader(c->hwo, h, sizeof *h);
            int16_t *dst = c->buf[c->cur];
            uint32_t take = avail < PUMP_FRAMES ? avail : PUMP_FRAMES;
            for (uint32_t i = 0; i < take; i++) {
                uint32_t idx = (c->rd + i) & RING_MASK;
                dst[i * 2]     = c->ring[idx * 2];
                dst[i * 2 + 1] = c->ring[idx * 2 + 1];
            }
            c->rd += take;
            if (take > 0) {
                c->last_l = dst[(take - 1) * 2];
                c->last_r = dst[(take - 1) * 2 + 1];
            }
            for (uint32_t i = take; i < PUMP_FRAMES; i++) {
                c->last_l = (int16_t)((c->last_l * 15) >> 4);
                c->last_r = (int16_t)((c->last_r * 15) >> 4);
                dst[i * 2]     = c->last_l;
                dst[i * 2 + 1] = c->last_r;
            }
            memset(h, 0, sizeof *h);
            h->lpData = (LPSTR)dst;
            h->dwBufferLength = PUMP_FRAMES * 4;
            W.waveOutPrepareHeader(c->hwo, h, sizeof *h);
            W.waveOutWrite(c->hwo, h, sizeof *h);
            c->cur = (c->cur + 1) % PUMP_BUFS;
            did_work = 1;
        }
        if (!did_work) Sleep(1);
    }
    for (int ch = 0; ch < AUDIO_CHANNELS; ch++) {
        ch_pump *c = &g_ch[ch];
        if (!c->hwo) continue;
        W.waveOutReset(c->hwo);
        for (int i = 0; i < PUMP_BUFS; i++)
            if (c->hdr[i].dwFlags & WHDR_PREPARED) W.waveOutUnprepareHeader(c->hwo, &c->hdr[i], sizeof c->hdr[i]);
    }
    return 0;
}

static void ring_push(int ch, const int16_t *pcm, uint32_t frames) {
    if (!g_winmm_ok || ch < 0 || ch >= AUDIO_CHANNELS || !frames) return;
    ch_pump *c = &g_ch[ch];
    if (!c->hwo) {
        WAVEFORMATEX wf;
        memset(&wf, 0, sizeof wf);
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 2;
        wf.nSamplesPerSec = AUDIO_RATE;
        wf.wBitsPerSample = 16;
        wf.nBlockAlign = 4;
        wf.nAvgBytesPerSec = AUDIO_RATE * 4;
        for (int i = 0; i < PUMP_BUFS; i++) c->hdr[i].dwFlags = WHDR_DONE;
        if (W.waveOutOpen(&c->hwo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;
    }
    int16_t tmp[4096 * 2];
    uint32_t off = 0;
    while (off < frames) {
        uint32_t n = frames - off;
        if (n > 4096) n = 4096;
        const int16_t *src = pcm + off * 2;
        if (g_gain != 1.0f || g_master != 1.0f) {
            apply_gain(src, tmp, n);
            src = tmp;
        }
        uint32_t used = c->wr - c->rd;
        uint32_t free_sp = used < RING_FRAMES ? RING_FRAMES - used : 0;
        if (n > free_sp) c->rd += (n - free_sp);
        for (uint32_t i = 0; i < n; i++) {
            uint32_t idx = (c->wr + i) & RING_MASK;
            c->ring[idx * 2]     = src[i * 2];
            c->ring[idx * 2 + 1] = src[i * 2 + 1];
        }
        c->wr += n;
        off += n;
    }
}
#else
static void ring_push(int ch, const int16_t *pcm, uint32_t frames) { (void)ch; (void)pcm; (void)frames; }
#endif

static void wav_header(FILE *f, uint32_t data_bytes) {
    uint8_t h[44];
    const uint32_t rate = AUDIO_RATE, byte_rate = AUDIO_RATE * 4;
    memcpy(h, "RIFF", 4);
    uint32_t v = 36 + data_bytes; memcpy(h + 4, &v, 4);
    memcpy(h + 8, "WAVEfmt ", 8);
    v = 16; memcpy(h + 16, &v, 4);
    uint16_t s = 1; memcpy(h + 20, &s, 2);
    s = 2; memcpy(h + 22, &s, 2);
    memcpy(h + 24, &rate, 4);
    memcpy(h + 28, &byte_rate, 4);
    s = 4; memcpy(h + 32, &s, 2);
    s = 16; memcpy(h + 34, &s, 2);
    memcpy(h + 36, "data", 4);
    memcpy(h + 40, &data_bytes, 4);
    fseek(f, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, f);
    fseek(f, 0, SEEK_END);
}

static void sink(int ch, const int16_t *pcm, uint32_t frames) {
    duck_update();
    ring_push(ch, pcm, frames);
    if (g_wav) {
        fwrite(pcm, 4, frames, g_wav);
        g_wav_bytes += frames * 4;
    }
}

int audio_init(int want_device) {
    const char *dump = getenv("PSP2I_AUDIO_DUMP");
    if (dump && dump[0]) {
        g_wav = fopen(dump, "wb");
        if (g_wav) { wav_header(g_wav, 0); fprintf(stderr, "audio: recording output to %s\n", dump); }
    }
#ifdef _WIN32
    if (want_device && winmm_load() == 0) {
        g_winmm_ok = 1;
        g_run = 1;
        g_thread = CreateThread(NULL, 0, audio_pump, NULL, 0, NULL);
        fprintf(stderr, "audio: playing through low-latency per-channel WinMM pump (44.1 kHz stereo)\n");
    }
#else
    (void)want_device;
#endif
    if (g_wav || want_device) psp_audio_set_sink(sink);
    return 0;
}

void audio_shutdown(void) {
#ifdef _WIN32
    if (g_thread) {
        g_run = 0;
        WaitForSingleObject(g_thread, 1000);
        CloseHandle(g_thread);
        g_thread = NULL;
    }
    for (int ch = 0; ch < AUDIO_CHANNELS; ch++) {
        if (g_ch[ch].hwo) {
            W.waveOutClose(g_ch[ch].hwo);
            g_ch[ch].hwo = NULL;
        }
    }
    if (g_winmm) { FreeLibrary(g_winmm); g_winmm = NULL; }
    g_winmm_ok = 0;
#endif
    if (g_wav) {
        wav_header(g_wav, g_wav_bytes);
        fclose(g_wav);
        g_wav = NULL;
        fprintf(stderr, "audio: recorded %.1f s\n", g_wav_bytes / 4.0 / AUDIO_RATE);
    }
}

