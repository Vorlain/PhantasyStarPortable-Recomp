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
/* psp2i_atrac: this project's build configuration for FFmpeg's ATRAC decoder
 * sources (our own file, standing in for the config.h FFmpeg's configure
 * script writes). Plain C only: no architecture-specific code. */
#ifndef PSP2I_FF_CONFIG_H
#define PSP2I_FF_CONFIG_H

#define ARCH_AARCH64 0
#define ARCH_ARM     0
#define ARCH_AVR32   0
#define ARCH_MIPS    0
#define ARCH_PPC     0
#define ARCH_SH4     0
#define ARCH_TOMI    0
#define ARCH_X86     0

#define HAVE_BIGENDIAN       0
#define HAVE_FAST_UNALIGNED  0
#define HAVE_MIPSFPU         0
#define HAVE_THREADS         0

#define CONFIG_HARDCODED_TABLES        0
#define CONFIG_MDCT                    1
#define CONFIG_SAFE_BITSTREAM_READER   1
#define CONFIG_SMALL                   0

#define av_restrict                    /* FFmpeg's configure picks restrict or nothing */

#endif
