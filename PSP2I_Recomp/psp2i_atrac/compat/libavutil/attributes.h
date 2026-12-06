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
/* psp2i_atrac: our own minimal stand-in for FFmpeg's libavutil/attributes.h
 * (compiler attribute macros). */
#ifndef PSP2I_FF_ATTRIBUTES_H
#define PSP2I_FF_ATTRIBUTES_H

#if defined(__GNUC__) || defined(__clang__)
#  define av_always_inline __attribute__((always_inline)) inline
#  define av_noinline      __attribute__((noinline))
#  define av_const         __attribute__((const))
#  define av_pure          __attribute__((pure))
#  define av_unused        __attribute__((unused))
#  define av_cold          __attribute__((cold))
#  define av_flatten       __attribute__((flatten))
#  define av_noreturn      __attribute__((noreturn))
#  define av_warn_unused_result __attribute__((warn_unused_result))
#  define av_builtin_constant_p __builtin_constant_p
#  define av_printf_format(f, a) __attribute__((format(printf, f, a)))
#elif defined(_MSC_VER)
#  define av_always_inline __forceinline
#  define av_noinline      __declspec(noinline)
#  define av_const
#  define av_pure
#  define av_unused
#  define av_cold
#  define av_flatten
#  define av_noreturn      __declspec(noreturn)
#  define av_warn_unused_result
#  define av_builtin_constant_p(x) 0
#  define av_printf_format(f, a)
#else
#  define av_always_inline inline
#  define av_noinline
#  define av_const
#  define av_pure
#  define av_unused
#  define av_cold
#  define av_flatten
#  define av_noreturn
#  define av_warn_unused_result
#  define av_builtin_constant_p(x) 0
#  define av_printf_format(f, a)
#endif
#define av_uninit(x) x
#define attribute_deprecated
#define attribute_align_arg
#define av_alias
#define AV_NOWARN_DEPRECATED(code) code
#ifndef av_restrict
#  define av_restrict
#endif

#endif
