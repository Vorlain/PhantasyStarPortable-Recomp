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
/* psp2i_atrac: this project's own minimal stand-ins for the parts of FFmpeg's
 * framework (libavutil, libavcodec) that FFmpeg's ATRAC decoder sources use.
 * Not FFmpeg code: only the names, types and behaviour those sources need --
 * a codec context and frame with the fields the decoders read and write,
 * logging, memory, error codes, asserts, once-only initialisation, channel
 * layouts and the codec descriptor. Each FFmpeg header the decoder includes
 * (libavutil/common.h, libavcodec/avcodec.h, ...) is a one-line include of
 * this file. */
#ifndef PSP2I_FFCOMPAT_H
#define PSP2I_FFCOMPAT_H

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "libavutil/attributes.h"
#include "libavutil/avconfig.h"

/* ---- small helpers (FFmpeg's names) ------------------------------------------------------ */

#define FFMIN(a, b) ((a) > (b) ? (b) : (a))
#define FFMAX(a, b) ((a) > (b) ? (a) : (b))
#define FFMIN3(a, b, c) FFMIN(FFMIN(a, b), c)
#define FFMAX3(a, b, c) FFMAX(FFMAX(a, b), c)
#define FFABS(a) ((a) >= 0 ? (a) : (-(a)))
#define FFSIGN(a) ((a) > 0 ? 1 : -1)
#define FFSWAP(type, a, b) do { type ffswap_tmp_ = (b); (b) = (a); (a) = ffswap_tmp_; } while (0)
#define FFALIGN(x, a) (((x) + (a) - 1) & ~((a) - 1))
#define FF_ARRAY_ELEMS(a) (sizeof(a) / sizeof((a)[0]))
#define FF_SIGNBIT(x) ((x) >> (CHAR_BIT * sizeof(x) - 1))
#define MKTAG(a, b, c, d) ((unsigned)(a) | ((unsigned)(b) << 8) | ((unsigned)(c) << 16) | ((unsigned)(d) << 24))
#define MKBETAG(a, b, c, d) ((unsigned)(d) | ((unsigned)(c) << 8) | ((unsigned)(b) << 16) | ((unsigned)(a) << 24))
#define NULL_IF_CONFIG_SMALL(x) x
#ifndef M_PI
#  define M_PI 3.14159265358979323846
#endif
#ifndef M_SQRT1_2
#  define M_SQRT1_2 0.70710678118654752440
#endif

static inline av_const int av_clip(int a, int lo, int hi) { return a < lo ? lo : a > hi ? hi : a; }
static inline av_const float av_clipf(float a, float lo, float hi) { return a < lo ? lo : a > hi ? hi : a; }
static inline av_const unsigned av_mod_uintp2(unsigned a, unsigned p) { return a & ((1U << p) - 1); }
/* floor(log2(v)), 0 for 0 */
static inline av_const int av_log2(unsigned v) { int n = 0; while (v >>= 1) n++; return n; }
static inline av_const int av_log2_16bit(unsigned v) { return av_log2(v & 0xFFFF); }

/* ---- errors and logging ------------------------------------------------------------------ */

#define FFERRTAG(a, b, c, d) (-(int)MKTAG(a, b, c, d))
#define AVERROR(e) (-(e))
#define AVERROR_INVALIDDATA  FFERRTAG('I', 'N', 'D', 'A')
#define AVERROR_PATCHWELCOME FFERRTAG('P', 'A', 'W', 'E')
#define AVERROR_BUG          FFERRTAG('B', 'U', 'G', '!')

#define AV_LOG_ERROR   16
#define AV_LOG_WARNING 24
#define AV_LOG_INFO    32
#define AV_LOG_DEBUG   48
void av_log(void *avcl, int level, const char *fmt, ...) av_printf_format(3, 4);
void avpriv_report_missing_feature(void *avc, const char *msg, ...) av_printf_format(2, 3);
void avpriv_request_sample(void *avc, const char *msg, ...) av_printf_format(2, 3);

#define ff_dlog(ctx, ...) do { } while (0)

#define av_assert0(cond) do { if (!(cond)) { av_log(NULL, AV_LOG_ERROR, "assertion %s failed at %s:%d\n", #cond, __FILE__, __LINE__); abort(); } } while (0)
#define av_assert1(cond) ((void)0)
#define av_assert2(cond) ((void)0)

/* ---- memory ------------------------------------------------------------------------------- */

void *av_malloc(size_t size);
void *av_mallocz(size_t size);
void *av_calloc(size_t n, size_t size);
void *av_malloc_array(size_t n, size_t size);
void *av_realloc_f(void *p, size_t n, size_t size);
void av_free(void *p);
void av_freep(void *pp);

#if defined(_MSC_VER)
#  define DECLARE_ALIGNED(n, t, v) __declspec(align(n)) t v
#else
#  define DECLARE_ALIGNED(n, t, v) t __attribute__((aligned(n))) v
#endif
#define DECLARE_ASM_CONST(n, t, v) static const DECLARE_ALIGNED(n, t, v)
/* LOCAL_ALIGNED(a, t, v, [n]): an aligned local array t v[n] */
#define LOCAL_ALIGNED(a, t, v, ...) DECLARE_ALIGNED(a, t, v) __VA_ARGS__
#define LOCAL_ALIGNED_16(t, v, ...) LOCAL_ALIGNED(16, t, v, __VA_ARGS__)
#define LOCAL_ALIGNED_32(t, v, ...) LOCAL_ALIGNED(32, t, v, __VA_ARGS__)

/* ---- once-only initialisation ----------------------------------------------------------- */

typedef volatile long AVOnce;
#define AV_ONCE_INIT 0
int ff_thread_once(AVOnce *control, void (*routine)(void));

/* ---- channel layouts -------------------------------------------------------------------- */

enum AVChannelOrder { AV_CHANNEL_ORDER_UNSPEC, AV_CHANNEL_ORDER_NATIVE };
typedef struct AVChannelLayout {
    enum AVChannelOrder order;
    int nb_channels;
    union { uint64_t mask; } u;
    void *opaque;
} AVChannelLayout;
#define PSP2I_LAYOUT(n, m) { AV_CHANNEL_ORDER_NATIVE, (n), { (m) }, NULL }
#define AV_CHANNEL_LAYOUT_MONO          PSP2I_LAYOUT(1, 0x4)
#define AV_CHANNEL_LAYOUT_STEREO        PSP2I_LAYOUT(2, 0x3)
#define AV_CHANNEL_LAYOUT_SURROUND      PSP2I_LAYOUT(3, 0x7)
#define AV_CHANNEL_LAYOUT_4POINT0       PSP2I_LAYOUT(4, 0x107)
#define AV_CHANNEL_LAYOUT_5POINT1_BACK  PSP2I_LAYOUT(6, 0x3F)
#define AV_CHANNEL_LAYOUT_6POINT1_BACK  PSP2I_LAYOUT(7, 0x13F)
#define AV_CHANNEL_LAYOUT_7POINT1       PSP2I_LAYOUT(8, 0x63F)
void av_channel_layout_uninit(AVChannelLayout *l);

/* ---- the codec context, packet, frame and descriptor ------------------------------------- */

enum AVMediaType { AVMEDIA_TYPE_UNKNOWN = -1, AVMEDIA_TYPE_VIDEO, AVMEDIA_TYPE_AUDIO };
enum AVCodecID { AV_CODEC_ID_NONE, AV_CODEC_ID_ATRAC3, AV_CODEC_ID_ATRAC3P, AV_CODEC_ID_ATRAC3AL, AV_CODEC_ID_ATRAC3PAL };
enum AVSampleFormat { AV_SAMPLE_FMT_NONE = -1, AV_SAMPLE_FMT_FLTP = 8 };

#define AV_CODEC_CAP_DR1        (1 << 1)
#define AV_CODEC_CAP_SUBFRAMES  (1 << 8)
#define AV_CODEC_FLAG_BITEXACT  (1 << 23)
#define AV_INPUT_BUFFER_PADDING_SIZE 64

typedef struct AVCodecContext {
    void *priv_data;
    enum AVCodecID codec_id;
    int block_align;
    AVChannelLayout ch_layout;
    uint8_t *extradata;
    int extradata_size;
    int flags;
    int frame_number;
    enum AVSampleFormat sample_fmt;
    void *opaque;                         /* at3_export.c: where ff_get_buffer puts the samples */
} AVCodecContext;

typedef struct AVPacket { uint8_t *data; int size; } AVPacket;

#define AV_NUM_DATA_POINTERS 8
typedef struct AVFrame {
    uint8_t *data[AV_NUM_DATA_POINTERS];
    uint8_t **extended_data;
    int nb_samples;
} AVFrame;

typedef struct AVCodec {
    const char *name, *long_name;
    enum AVMediaType type;
    enum AVCodecID id;
    int capabilities;
    const enum AVSampleFormat *sample_fmts;
} AVCodec;

#define FF_CODEC_CAP_INIT_THREADSAFE (1 << 0)
#define FF_CODEC_CAP_INIT_CLEANUP    (1 << 1)
enum { FF_CODEC_CB_TYPE_DECODE = 1 };
typedef struct FFCodec {
    AVCodec p;
    int caps_internal;
    int priv_data_size;
    int (*init)(AVCodecContext *);
    int (*close)(AVCodecContext *);
    int cb_type;
    union { int (*decode)(AVCodecContext *, AVFrame *, int *got_frame, AVPacket *); } cb;
} FFCodec;
#define FF_CODEC_DECODE_CB(func) .cb_type = FF_CODEC_CB_TYPE_DECODE, .cb.decode = (func)

/* The decoder's output buffers, which at3_export.c points avctx->opaque at:
 * ff_get_buffer hands the decoder these planes instead of allocating. */
typedef struct psp2i_out { float **planes; int nb_planes, max_samples; } psp2i_out;
int ff_get_buffer(AVCodecContext *avctx, AVFrame *frame, int flags);

#endif
