# psp2i_atrac

`psp2i_atrac.dll`: ATRAC3 / ATRAC3plus audio decoding in a small DLL. Programs
load it by name at run time and use only the functions `at3_export.c`
exports, so anyone can build their own and put it in place of a shipped one.

## Licence

Everything here is under the **GNU Lesser General Public License, version 2.1
or later** ([COPYING.LGPLv2.1](COPYING.LGPLv2.1)).

- **The decoder is FFmpeg's.** libavcodec's `atrac*.c` and the few files they
  use (bit reader, VLC, MDCT / FFT, sine windows, float DSP) are downloaded
  unchanged at configure time from FFmpeg's release tag `n5.1.4`:
  https://github.com/FFmpeg/FFmpeg/tree/n5.1.4. The configure step checks
  every downloaded file for FFmpeg's LGPL notice and leaves the DLL out if one
  lacks it.
- **This repository's own code**: `at3_export.c` (the DLL's interface),
  `compat/` (stand-ins for the parts of FFmpeg's framework the decoder
  touches: configuration, codec context and frame, logging, memory, once-only
  init, asserts) and the build scripts. Written for this DLL, not taken from
  FFmpeg, and licensed LGPL-2.1-or-later with it. Copyright (C) 2026 zmbkilla.
- FFmpeg's files keep their own authors' copyright notices; they are not
  stored in this repository, only downloaded by the build.

Every build also writes `licenses/psp2i_atrac-source.zip` next to the DLL:
the complete source of that exact build (FFmpeg's files included), which ships
with it.

## Build

CMake 3.16 or newer and a C compiler (e.g. Visual Studio):

    cmake -S . -B build
    cmake --build build --config Release

The DLL is `build/Release/psp2i_atrac.dll` (or `build/psp2i_atrac.dll` with a
single-configuration generator), with `licenses/` beside it. Configuring once
needs internet access to download FFmpeg's files; set `PSP2I_FFMPEG_DIR` to an
existing copy of them (the source zip has one) to build offline.

Another CMake project can also build it with `add_subdirectory()`.
