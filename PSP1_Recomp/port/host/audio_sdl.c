#include "audio_sdl.h"
#include "atrac_at3.h"
#include "duck.h"
#include <psprecomp/hle.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define AUDIO_RATE     44100
#define AUDIO_CHANNELS 8
static FILE    *g_wav;
static uint32_t g_wav_bytes;
#define HOLD_MS 500
static float g_master = 1.0f, g_gain = 1.0f;
void audio_set_master(float v) { g_master = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

static volatile int g_att_on;
static float g_att[3] = { 1.0f, 1.0f, 1.0f };
static int   g_ducked = -1;
static float db_gain(int db) { return db >= 0 ? 1.0f : powf(10.0f, (float)db / 20.0f); }

void audio_set_attenuation(int on, int effects_db, int voice_db, int music_db) {
    g_att[0] = db_gain(effects_db); g_att[1] = db_gain(voice_db); g_att[2] = db_gain(music_db);
    g_att_on = on; g_ducked = -1;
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
    MMRESULT (WINAPI *timeBeginPeriod)(UINT);
    MMRESULT (WINAPI *timeEndPeriod)(UINT);
} W;

#define RING_FRAMES  262144
#define RING_MASK    (RING_FRAMES - 1)
#define PUMP_FRAMES  1024
#define PUMP_BUFS    6

typedef struct {
    int16_t           ring[RING_FRAMES * 2];
    volatile uint32_t wr, rd;
    int16_t           last_l, last_r;
} ch_ring;

static void audio_log_event(const char *fmt, ...) {
    FILE *f = fopen("D:\\Games\\Phantasy Star\\audio_hangup_log.txt", "a");
    if (!f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(f, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fprintf(f, "\n");
    fclose(f);
}
static HMODULE g_winmm;
static int g_failsafe_mute_frames = 0;
static uint64_t g_last_write_ms = 0; static int g_winmm_ok;
static HANDLE g_thread; static volatile LONG g_run;
static HWAVEOUT g_hwo;
static WAVEHDR g_hdr[PUMP_BUFS];
static int16_t g_buf[PUMP_BUFS][PUMP_FRAMES * 2];
static ch_ring g_ch[AUDIO_CHANNELS];

static int winmm_load(void) {
    g_winmm = LoadLibraryA("winmm.dll");
    if (!g_winmm) return -1;
#define GET(f) do { *(FARPROC *)&W.f = GetProcAddress(g_winmm, #f); if (!W.f) return -1; } while (0)
    GET(waveOutOpen); GET(waveOutPrepareHeader); GET(waveOutUnprepareHeader);
    GET(waveOutWrite); GET(waveOutReset); GET(waveOutClose);
    *(FARPROC *)&W.timeBeginPeriod = GetProcAddress(g_winmm, "timeBeginPeriod");
    *(FARPROC *)&W.timeEndPeriod = GetProcAddress(g_winmm, "timeEndPeriod");
#undef GET
    return 0;
}

static DWORD WINAPI audio_pump(LPVOID unused) {
    (void)unused;
    int cur = 0;
    while (g_run) {
        if (!g_hwo) { Sleep(2); continue; }
        WAVEHDR *h = &g_hdr[cur];
        if (!(h->dwFlags & WHDR_DONE)) { Sleep(1); continue; }
        if (h->dwFlags & WHDR_PREPARED) W.waveOutUnprepareHeader(g_hwo, h, sizeof *h);
        int32_t mix[PUMP_FRAMES * 2];
        memset(mix, 0, sizeof mix);
        for (int ch = 0; ch < AUDIO_CHANNELS; ch++) {
            ch_ring *c = &g_ch[ch];
            int32_t avail = (int32_t)(c->wr - c->rd);
            if (avail <= 0) {
                c->rd = c->wr;
                for (uint32_t i = 0; i < PUMP_FRAMES; i++) {
                    c->last_l = (int16_t)((c->last_l * 15) >> 4);
                    c->last_r = (int16_t)((c->last_r * 15) >> 4);
                    mix[i * 2] += c->last_l; mix[i * 2 + 1] += c->last_r;
                }
                continue;
            }
            uint32_t take = (uint32_t)avail < PUMP_FRAMES ? (uint32_t)avail : PUMP_FRAMES;
            for (uint32_t i = 0; i < take; i++) {
                uint32_t idx = (c->rd + i) & RING_MASK;
                mix[i * 2] += c->ring[idx * 2]; mix[i * 2 + 1] += c->ring[idx * 2 + 1];
            }
            c->rd += take;
            if (take > 0) { uint32_t li = (c->rd - 1) & RING_MASK; c->last_l = c->ring[li * 2]; c->last_r = c->ring[li * 2 + 1]; }
            for (uint32_t i = take; i < PUMP_FRAMES; i++) {
                c->last_l = (int16_t)((c->last_l * 15) >> 4);
                c->last_r = (int16_t)((c->last_r * 15) >> 4);
                mix[i * 2] += c->last_l; mix[i * 2 + 1] += c->last_r;
            }
        }
        int16_t *dst = g_buf[cur];
        if (g_failsafe_mute_frames > 0) { memset(dst, 0, PUMP_FRAMES * 4); g_failsafe_mute_frames -= PUMP_FRAMES; if (g_failsafe_mute_frames <= 0) audio_log_event("FAILSAFE RELEASED: resuming clean audio"); }
        for (uint32_t i = 0; i < PUMP_FRAMES * 2; i++) {
            int32_t v = mix[i];
            dst[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        memset(h, 0, sizeof *h);
        h->lpData = (LPSTR)dst; h->dwBufferLength = PUMP_FRAMES * 4;
        W.waveOutPrepareHeader(g_hwo, h, sizeof *h);
        W.waveOutWrite(g_hwo, h, sizeof *h);
        cur = (cur + 1) % PUMP_BUFS;
    }
    if (g_hwo) {
        W.waveOutReset(g_hwo);
        for (int i = 0; i < PUMP_BUFS; i++)
            if (g_hdr[i].dwFlags & WHDR_PREPARED) W.waveOutUnprepareHeader(g_hwo, &g_hdr[i], sizeof g_hdr[i]);
    }
    return 0;
}

static void ring_push(int ch, const int16_t *pcm, uint32_t frames) {
    if (!g_winmm_ok || ch < 0 || ch >= AUDIO_CHANNELS || !frames) return;
    ch_ring *c = &g_ch[ch];
    int16_t tmp[4096 * 2];
    uint32_t off = 0;
    while (off < frames) {
        uint32_t n = frames - off; if (n > 4096) n = 4096;
        const int16_t *src = pcm + off * 2;
        if (g_gain != 1.0f || g_master != 1.0f) { apply_gain(src, tmp, n); src = tmp; }
        int32_t used = (int32_t)(c->wr - c->rd);
        if (used < 0) { c->rd = c->wr; used = 0; }
        uint32_t free_sp = (uint32_t)used < RING_FRAMES ? RING_FRAMES - (uint32_t)used : 0;
        if (n > free_sp) c->rd += (n - free_sp);
        for (uint32_t i = 0; i < n; i++) {
            uint32_t idx = (c->wr + i) & RING_MASK;
            c->ring[idx * 2] = src[i * 2]; c->ring[idx * 2 + 1] = src[i * 2 + 1];
        }
        c->wr += n; off += n;
    }
}
#else
static void ring_push(int ch, const int16_t *pcm, uint32_t frames) { (void)ch; (void)pcm; (void)frames; }
#endif

static void wav_header(FILE *f, uint32_t data_bytes) {
    uint8_t h[44]; const uint32_t rate = AUDIO_RATE, byte_rate = AUDIO_RATE * 4;
    memcpy(h, "RIFF", 4); uint32_t v = 36 + data_bytes; memcpy(h + 4, &v, 4);
    memcpy(h + 8, "WAVEfmt ", 8); v = 16; memcpy(h + 16, &v, 4);
    uint16_t s = 1; memcpy(h + 20, &s, 2); s = 2; memcpy(h + 22, &s, 2);
    memcpy(h + 24, &rate, 4); memcpy(h + 28, &byte_rate, 4);
    s = 4; memcpy(h + 32, &s, 2); s = 16; memcpy(h + 34, &s, 2);
    memcpy(h + 36, "data", 4); memcpy(h + 40, &data_bytes, 4);
    fseek(f, 0, SEEK_SET); fwrite(h, 1, sizeof h, f); fseek(f, 0, SEEK_END);
}

static void sink(int ch, const int16_t *pcm, uint32_t frames) {
    duck_update(); ring_push(ch, pcm, frames);
    if (g_wav) { fwrite(pcm, 4, frames, g_wav); g_wav_bytes += frames * 4; }
}

int audio_init(int want_device) {
    const char *dump = getenv("PSP2I_AUDIO_DUMP");
    if (dump && dump[0]) { g_wav = fopen(dump, "wb"); if (g_wav) wav_header(g_wav, 0); }
#ifdef _WIN32
    if (want_device && winmm_load() == 0) {
        if (W.timeBeginPeriod) W.timeBeginPeriod(1);
        WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 2, AUDIO_RATE, AUDIO_RATE * 4, 4, 16, 0 };
        for (int i = 0; i < PUMP_BUFS; i++) g_hdr[i].dwFlags = WHDR_DONE;
        if (W.waveOutOpen(&g_hwo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
            g_winmm_ok = 1; g_run = 1;
            g_thread = CreateThread(NULL, 0, audio_pump, NULL, 0, NULL);
            if (g_thread) SetThreadPriority(g_thread, THREAD_PRIORITY_HIGHEST);
        }
    }
#else
    (void)want_device;
#endif
    if (g_wav || want_device) psp_audio_set_sink(sink);
    return 0;
}

void audio_shutdown(void) {
#ifdef _WIN32
    if (g_run) { InterlockedExchange(&g_run, 0); if (g_thread) { WaitForSingleObject(g_thread, 2000); CloseHandle(g_thread); g_thread = NULL; } }
    if (g_hwo) { W.waveOutClose(g_hwo); g_hwo = NULL; }
    if (W.timeEndPeriod) W.timeEndPeriod(1);
    if (g_winmm) { FreeLibrary(g_winmm); g_winmm = NULL; }
#endif
    if (g_wav) { wav_header(g_wav, g_wav_bytes); fclose(g_wav); g_wav = NULL; }
}