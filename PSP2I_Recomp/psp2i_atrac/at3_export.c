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
/* psp2i_atrac.dll's interface (this project's own code): opens FFmpeg's
 * ATRAC3plus / ATRAC3 decoder through compat/ffcompat.h and decodes one
 * frame per call into the caller's float planes. Programs load these by
 * name; psp2i_atrac_api() is the interface version. */
#include "ffcompat.h"

#ifdef _WIN32
#  define AT3_EXPORT __declspec(dllexport)
#else
#  define AT3_EXPORT __attribute__((visibility("default")))
#endif

extern const FFCodec ff_atrac3p_decoder;
extern const FFCodec ff_atrac3_decoder;

#define MAX_SAMPLES 2048                  /* an ATRAC3plus frame; ATRAC3's is 1024 */

typedef struct {
    AVCodecContext avctx;
    const FFCodec *codec;
    int channels, block_align;
    uint8_t *extra;
    int extra_size;
    float *planes[2];
    psp2i_out out;
} at3_dec;

static void dec_free(at3_dec *d) {
    if (d->avctx.priv_data && d->codec->close) d->codec->close(&d->avctx);
    av_freep(&d->avctx.priv_data);
}

/* (Re)initialises the decoder from the parameters open() was given. */
static int dec_init(at3_dec *d) {
    AVCodecContext *c = &d->avctx;
    memset(c, 0, sizeof *c);
    c->priv_data = av_mallocz(d->codec->priv_data_size);
    if (!c->priv_data) return AVERROR(ENOMEM);
    c->codec_id = d->codec->p.id;
    c->block_align = d->block_align;
    c->ch_layout.order = AV_CHANNEL_ORDER_UNSPEC;
    c->ch_layout.nb_channels = d->channels;
    c->extradata = d->extra;
    c->extradata_size = d->extra_size;
    c->opaque = &d->out;
    const int rc = d->codec->init(c);
    if (rc < 0) dec_free(d);
    return rc;
}

static void *dec_open(const FFCodec *codec, int channels, int *block_align, const uint8_t *extra, int extra_size) {
    if (channels < 1 || channels > 2 || !block_align || *block_align <= 0) return NULL;
    at3_dec *d = (at3_dec *)calloc(1, sizeof *d);
    if (!d) return NULL;
    d->codec = codec;
    d->channels = channels;
    d->block_align = *block_align;
    if (extra_size > 0) {
        d->extra = (uint8_t *)av_mallocz(extra_size + AV_INPUT_BUFFER_PADDING_SIZE);
        if (!d->extra) { free(d); return NULL; }
        memcpy(d->extra, extra, extra_size);
        d->extra_size = extra_size;
    }
    d->out.planes = d->planes;
    d->out.nb_planes = 2;
    d->out.max_samples = MAX_SAMPLES;
    if (dec_init(d) < 0) { av_free(d->extra); free(d); return NULL; }
    *block_align = d->avctx.block_align;
    return d;
}

static void dec_close(void *ctx) {
    at3_dec *d = (at3_dec *)ctx;
    if (!d) return;
    dec_free(d);
    av_free(d->extra);
    free(d);
}

/* The decoder has no flush entry point: a fresh one is the same state. */
static void dec_flush(void *ctx) {
    at3_dec *d = (at3_dec *)ctx;
    if (!d) return;
    dec_free(d);
    dec_init(d);
}

/* Decodes one frame; returns the bytes used (< 0 on error), *samples the samples per channel. */
static int dec_decode(void *ctx, float *left, float *right, int *samples, const uint8_t *buf, int size) {
    at3_dec *d = (at3_dec *)ctx;
    *samples = 0;
    if (!d || !d->avctx.priv_data) return AVERROR(EINVAL);
    /* The bit reader may look past the end: give it a padded copy. */
    uint8_t pkt_buf[4096 + AV_INPUT_BUFFER_PADDING_SIZE];
    if (size <= 0 || size > 4096) return AVERROR_INVALIDDATA;
    memcpy(pkt_buf, buf, size);
    memset(pkt_buf + size, 0, AV_INPUT_BUFFER_PADDING_SIZE);
    AVPacket pkt = { pkt_buf, size };
    AVFrame frame;
    memset(&frame, 0, sizeof frame);
    frame.extended_data = frame.data;     /* as a fresh FFmpeg frame: the decoders read it before ff_get_buffer */
    d->planes[0] = left;
    d->planes[1] = right;
    int got = 0;
    const int rc = d->codec->cb.decode(&d->avctx, &frame, &got, &pkt);
    d->avctx.frame_number++;
    if (rc < 0) return rc;
    if (got) *samples = frame.nb_samples;
    return rc;
}

AT3_EXPORT int psp2i_atrac_api(void) { return 1; }

AT3_EXPORT void *psp2i_at3p_open(int channels, int *block_align) {
    return dec_open(&ff_atrac3p_decoder, channels, block_align, NULL, 0);
}
AT3_EXPORT void psp2i_at3p_close(void *ctx) { dec_close(ctx); }
AT3_EXPORT void psp2i_at3p_flush(void *ctx) { dec_flush(ctx); }
AT3_EXPORT int psp2i_at3p_decode(void *ctx, float *left, float *right, int *samples, const uint8_t *buf, int size) {
    return dec_decode(ctx, left, right, samples, buf, size);
}

AT3_EXPORT void *psp2i_at3_open(int channels, int *block_align, const uint8_t *extra, int extra_size) {
    return dec_open(&ff_atrac3_decoder, channels, block_align, extra, extra_size);
}
AT3_EXPORT void psp2i_at3_close(void *ctx) { dec_close(ctx); }
AT3_EXPORT void psp2i_at3_flush(void *ctx) { dec_flush(ctx); }
AT3_EXPORT int psp2i_at3_decode(void *ctx, float *left, float *right, int *samples, const uint8_t *buf, int size) {
    return dec_decode(ctx, left, right, samples, buf, size);
}
