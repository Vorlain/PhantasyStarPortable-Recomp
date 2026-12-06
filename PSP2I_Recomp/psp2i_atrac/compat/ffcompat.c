/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 zmbkilla
 *
 * This file is part of psp2i_atrac.dll (the psp2i_atrac repository).
 *
 * It is free software; you can redistribute it and/or modify it under the
 * terms of the GNU Lesser General Public License as published by the Free
 * Software Foundation; either version 2.1 of the License, or (at your option)
 * any later version.
 *
 * It is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
 * A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more
 * details (COPYING.LGPLv2.1, shipped in licenses/ next to the DLL).
 */
/* psp2i_atrac: the functions behind ffcompat.h (this project's own code). */
#include <stdarg.h>
#include <stdio.h>

#include "ffcompat.h"

#ifdef _WIN32
#  include <malloc.h>
#  include <windows.h>
#endif

/* ---- logging: errors and warnings to stderr, the rest dropped ------------ */

static void vlog(int level, const char *fmt, va_list ap) {
    if (level > AV_LOG_WARNING) return;
    fputs("atrac: ", stderr);
    vfprintf(stderr, fmt, ap);
}

void av_log(void *avcl, int level, const char *fmt, ...) {
    va_list ap;
    (void)avcl;
    va_start(ap, fmt);
    vlog(level, fmt, ap);
    va_end(ap);
}

void avpriv_report_missing_feature(void *avc, const char *msg, ...) {
    va_list ap;
    (void)avc;
    va_start(ap, msg);
    vlog(AV_LOG_WARNING, msg, ap);
    va_end(ap);
    fputs(" is not implemented\n", stderr);
}

void avpriv_request_sample(void *avc, const char *msg, ...) {
    va_list ap;
    (void)avc;
    va_start(ap, msg);
    vlog(AV_LOG_WARNING, msg, ap);
    va_end(ap);
    fputs(" (unsupported stream)\n", stderr);
}

/* ---- memory: 64-byte aligned, as the decoder's DECLARE_ALIGNED members expect ------------- */

#define ALIGN 64

void *av_malloc(size_t size) {
    if (!size) size = 1;
#ifdef _WIN32
    return _aligned_malloc(size, ALIGN);
#else
    void *p = NULL;
    return posix_memalign(&p, ALIGN, size) ? NULL : p;
#endif
}

void *av_mallocz(size_t size) {
    void *p = av_malloc(size);
    if (p) memset(p, 0, size);
    return p;
}

void *av_malloc_array(size_t n, size_t size) {
    if (size && n > SIZE_MAX / size) return NULL;
    return av_malloc(n * size);
}

void *av_calloc(size_t n, size_t size) {
    if (size && n > SIZE_MAX / size) return NULL;
    return av_mallocz(n * size);
}

/* Resizes p to n * size; on failure p is freed and NULL returned. */
void *av_realloc_f(void *p, size_t n, size_t size) {
    void *r;
    if (size && n > SIZE_MAX / size) { av_free(p); return NULL; }
    size *= n;
    if (!size) size = 1;
#ifdef _WIN32
    r = _aligned_realloc(p, size, ALIGN);
#else
    r = realloc(p, size);
#endif
    if (!r) av_free(p);
    return r;
}

void av_free(void *p) {
#ifdef _WIN32
    _aligned_free(p);
#else
    free(p);
#endif
}

void av_freep(void *pp) {
    void *p;
    memcpy(&p, pp, sizeof p);
    memset(pp, 0, sizeof p);
    av_free(p);
}

/* ---- once-only initialisation: 0 not run, 1 running, 2 done -------------------------------- */

static long cas(AVOnce *v, long want, long to) {
#ifdef _WIN32
    return InterlockedCompareExchange(v, to, want);
#else
    return __sync_val_compare_and_swap(v, want, to);
#endif
}

int ff_thread_once(AVOnce *control, void (*routine)(void)) {
    long s = cas(control, 0, 1);
    if (s == 0) {
        routine();
        cas(control, 1, 2);
    } else {
        while (cas(control, 2, 2) != 2) {
#ifdef _WIN32
            Sleep(0);
#endif
        }
    }
    return 0;
}

void av_channel_layout_uninit(AVChannelLayout *l) { memset(l, 0, sizeof *l); }

/* ---- the decoder's output: the caller's float planes, set in avctx->opaque ------------------ */

int ff_get_buffer(AVCodecContext *avctx, AVFrame *frame, int flags) {
    psp2i_out *o = (psp2i_out *)avctx->opaque;
    (void)flags;
    if (!o || avctx->ch_layout.nb_channels > o->nb_planes || frame->nb_samples > o->max_samples)
        return AVERROR(EINVAL);
    for (int i = 0; i < AV_NUM_DATA_POINTERS; i++)
        frame->data[i] = i < avctx->ch_layout.nb_channels ? (uint8_t *)o->planes[i] : NULL;
    frame->extended_data = frame->data;
    return 0;
}
