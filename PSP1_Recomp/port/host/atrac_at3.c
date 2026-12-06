#include "atrac_at3.h"
#include <psprecomp/hle.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32) || defined(__unix__) || defined(__APPLE__)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define AT3_LIB "psp2i_atrac.dll"
#else
#include <dlfcn.h>
#ifdef __APPLE__
#define AT3_LIB "libpsp2i_atrac.dylib"
#else
#define AT3_LIB "libpsp2i_atrac.so"
#endif
#endif

static struct {
    int   (*api)(void);
    void *(*open)(int channels, int *block_align);
    void  (*close)(void *ctx);
    void  (*flush)(void *ctx);
    int   (*decode)(void *ctx, float *l, float *r, int *samples, const uint8_t *buf, int size);
} A;

typedef struct {
    void *ctx;
    int channels, block_align, fails;
    int mute_hold;        /* samples of clean silence remaining during failsafe */
    float env;            /* smooth envelope [0.0 .. 1.0] for click-free fade-out / fade-in */
    int16_t tail_l, tail_r;
    float l[2048], r[2048];
} dec;

static float g_gain = 1.0f;
static volatile float g_duck_target = 1.0f;
static float g_duck = 1.0f;
void atrac_at3_set_gain(float g) { g_gain = g < 0.0f ? 0.0f : g > 1.0f ? 1.0f : g; }
void atrac_at3_set_duck(float g) { g_duck_target = g < 0.0f ? 0.0f : g > 1.0f ? 1.0f : g; }

static int16_t to16(float v, float gain) {
    int x = (int)(v * gain * 32767.0f);
    return (int16_t)(x < -32768 ? -32768 : x > 32767 ? 32767 : x);
}

static void *dec_open(int at3plus, int channels, int block_align, int sample_rate) {
    (void)sample_rate;
    if (!at3plus) return NULL;
    dec *d = (dec *)calloc(1, sizeof *d);
    if (!d) return NULL;
    d->channels = channels == 1 ? 1 : 2;
    d->block_align = block_align;
    d->ctx = A.open(d->channels, &d->block_align);
    if (!d->ctx) { free(d); return NULL; }
    d->env = 0.0f;
    return d;
}

static int dec_decode(void *p, const uint8_t *frame, int size, int16_t *out, int max) {
    dec *d = (dec *)p;
    if (!d || !d->ctx) return -1;
    int n = 0;
    int rc = A.decode(d->ctx, d->l, d->r, &n, frame, size);
    if (rc < 0) {
        A.close(d->ctx);
        d->ctx = A.open(d->channels, &d->block_align);
        if (d->ctx) rc = A.decode(d->ctx, d->l, d->r, &n, frame, size);
    }
    if (rc < 0) {
        /* Smoothly ramp last valid sample down to zero over ~12 ms so there is zero pop, then hold 4s mute */
        int z = max < 2048 ? max : 2048;
        for (int i = 0; i < z; i++) {
            d->tail_l = (int16_t)((d->tail_l * 63) >> 6);
            d->tail_r = (int16_t)((d->tail_r * 63) >> 6);
            out[i * 2]     = d->tail_l;
            out[i * 2 + 1] = d->tail_r;
        }
        d->env = 0.0f;
        d->mute_hold = 44100 / 4;
        return ++d->fails >= 4 ? -1 : z;
    }
    d->fails = 0;
    if (n > 2048) n = 2048;
    if (n > max) n = max;

    if (d->mute_hold > 0) {
        for (int i = 0; i < n; i++) {
            d->tail_l = (int16_t)((d->tail_l * 63) >> 6);
            d->tail_r = (int16_t)((d->tail_r * 63) >> 6);
            out[i * 2]     = d->tail_l;
            out[i * 2 + 1] = d->tail_r;
        }
        d->mute_hold -= n;
        d->env = 0.0f;
        return n;
    }

    const float *r = d->channels == 2 ? d->r : d->l;
    const float target = g_duck_target, down = 1.0f / (0.15f * 44100.0f), up = 1.0f / (0.5f * 44100.0f);
    const float fade_in_step = 1.0f / (0.35f * 44100.0f); /* 350 ms smooth fade-in */
    float duck = g_duck;
    for (int i = 0; i < n; i++) {
        if (duck > target) { duck -= down; if (duck < target) duck = target; }
        else if (duck < target) { duck += up; if (duck > target) duck = target; }
        if (d->env < 1.0f) { d->env += fade_in_step; if (d->env > 1.0f) d->env = 1.0f; }
        const float g = g_gain * duck * d->env;
        d->tail_l = to16(d->l[i], g);
        d->tail_r = to16(r[i], g);
        out[i * 2]     = d->tail_l;
        out[i * 2 + 1] = d->tail_r;
    }
    g_duck = duck;
    return n;
}

static void dec_reset(void *p) {
    dec *d = (dec *)p;
    if (!d) return;
    if (d->ctx) A.close(d->ctx);
    d->ctx = A.open(d->channels, &d->block_align);
    d->fails = 0;
    d->env = 0.0f;
    d->mute_hold = 44100 / 4;
}

static void dec_close(void *p) {
    dec *d = (dec *)p;
    if (!d) return;
    if (d->ctx) A.close(d->ctx);
    free(d);
}

static const psp_atrac_codec CODEC = { "psp2i_atrac (FFmpeg ATRAC3plus, LGPL)", dec_open, dec_decode, dec_reset, dec_close };

#ifdef _WIN32
static void *lib_open(const char *dir) {
    char path[900];
    snprintf(path, sizeof path, "%s\\" AT3_LIB, dir);
    return (void *)LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
}
static void *lib_sym(void *m, const char *name) { return (void *)GetProcAddress((HMODULE)m, name); }
static void lib_close(void *m) { FreeLibrary((HMODULE)m); }
#else
static void *lib_open(const char *dir) {
    char path[900];
    snprintf(path, sizeof path, "%s/" AT3_LIB, dir ? dir : ".");
    void *m = dir ? dlopen(path, RTLD_NOW) : NULL;
    return m ? m : dlopen(AT3_LIB, RTLD_NOW);
}
static void *lib_sym(void *m, const char *name) { return dlsym(m, name); }
static void lib_close(void *m) { dlclose(m); }
#endif

int atrac_at3_init(const char *exedir) {
    void *m = lib_open(exedir);
    if (!m) return -1;
    *(void **)&A.api    = lib_sym(m, "psp2i_atrac_api");
    *(void **)&A.open   = lib_sym(m, "psp2i_at3p_open");
    *(void **)&A.close  = lib_sym(m, "psp2i_at3p_close");
    *(void **)&A.flush  = lib_sym(m, "psp2i_at3p_flush");
    *(void **)&A.decode = lib_sym(m, "psp2i_at3p_decode");
    if (!A.api || !A.open || !A.close || !A.flush || !A.decode || A.api() != 1) {
        lib_close(m);
        return -1;
    }
    psp_atrac_set_codec(&CODEC);
    return 0;
}
#else
int atrac_at3_init(const char *exedir) { (void)exedir; return -1; }
void atrac_at3_set_gain(float g) { (void)g; }
void atrac_at3_set_duck(float g) { (void)g; }
#endif