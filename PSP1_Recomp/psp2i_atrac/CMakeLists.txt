# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright (C) 2026 zmbkilla
# Part of psp2i_atrac; GNU Lesser General Public License 2.1 or later (COPYING.LGPLv2.1).
#
# Built on its own (cmake -S . -B build) or from another CMake project
# (add_subdirectory).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(psp2i_atrac C)
endif()

# psp2i_atrac.dll -- ATRAC3 / ATRAC3plus decoding.
#
# The decoder is FFmpeg's own: libavcodec's atrac*.c, with the bit reader,
# VLC builder, MDCT / FFT, sine windows and float DSP they use, downloaded at
# configure time from FFmpeg's release tag below (reproducible builds). All
# of it is under the GNU Lesser General Public License 2.1 or later; the
# configure step checks every downloaded file for FFmpeg's LGPL notice and
# leaves the DLL out if one lacks it. It is built as its own DLL and loaded at
# run time by the program that uses it, which never links it -- the LGPL boundary
# is the DLL. The LGPL text and a note on where the source comes from ship
# next to it (licenses/).
#
# compat/ is this project's own: stand-ins for the parts of FFmpeg's
# framework the decoder touches (configuration, the codec context and frame,
# logging, memory, once-only init, asserts) -- not FFmpeg code. at3_export.c is
# the DLL's interface.

set(PSP2I_FFMPEG_TAG "n5.1.4" CACHE STRING "FFmpeg release tag the ATRAC decoder sources come from")
# PSP2I_FFMPEG_DIR: an existing copy of those files (the source zip below
# carries one) instead of downloading them.
if(PSP2I_FFMPEG_DIR)
    set(FF_DIR "${PSP2I_FFMPEG_DIR}")
else()
    set(FF_DIR "${CMAKE_BINARY_DIR}/_deps/ffmpeg_atrac/${PSP2I_FFMPEG_TAG}")
endif()
set(FF_URL "https://raw.githubusercontent.com/FFmpeg/FFmpeg/${PSP2I_FFMPEG_TAG}")
set(FF_FILES
    libavcodec/atrac.c libavcodec/atrac.h libavcodec/atrac3.c libavcodec/atrac3data.h
    libavcodec/atrac3plus.c libavcodec/atrac3plus.h libavcodec/atrac3plus_data.h
    libavcodec/atrac3plusdec.c libavcodec/atrac3plusdsp.c
    libavcodec/get_bits.h libavcodec/vlc.c libavcodec/vlc.h libavcodec/mathops.h libavcodec/bytestream.h
    libavcodec/fft.h libavcodec/fft-internal.h libavcodec/fft_template.c libavcodec/fft_float.c
    libavcodec/fft_init_table.c libavcodec/fft_table.h libavcodec/mdct_template.c libavcodec/mdct_float.c
    libavcodec/sinewin.h libavcodec/sinewin_tablegen.h libavcodec/sinewin.c
    libavcodec/avfft.h
    libavutil/float_dsp.c libavutil/float_dsp.h libavutil/intreadwrite.h libavutil/bswap.h
    libavutil/qsort.h libavutil/reverse.h libavutil/reverse.c)
set(FF_SOURCES
    libavcodec/atrac.c libavcodec/atrac3.c libavcodec/atrac3plus.c libavcodec/atrac3plusdec.c
    libavcodec/atrac3plusdsp.c libavcodec/vlc.c libavcodec/fft_float.c libavcodec/fft_init_table.c
    libavcodec/mdct_float.c libavcodec/sinewin.c libavutil/float_dsp.c libavutil/reverse.c)

set(FF_OK TRUE)
foreach(f ${FF_FILES})
    if(NOT EXISTS "${FF_DIR}/${f}")
        file(DOWNLOAD "${FF_URL}/${f}" "${FF_DIR}/${f}" STATUS st TIMEOUT 60)
        list(GET st 0 code)
        if(NOT code EQUAL 0)
            file(REMOVE "${FF_DIR}/${f}")
            set(FF_OK FALSE)
            message(WARNING "ATRAC: could not download FFmpeg's ${f} (${st}); ATRAC music will be silent")
            break()
        endif()
    endif()
    # The licence guard: FFmpeg's LGPL notice in the file's header, or the file is not used.
    file(READ "${FF_DIR}/${f}" head LIMIT 2000)
    string(REGEX REPLACE "[ \t\r\n*]+" " " head "${head}")
    if(NOT head MATCHES "GNU Lesser General Public License")
        set(FF_OK FALSE)
        message(WARNING "ATRAC: ${f} does not carry FFmpeg's LGPL notice; the decoder DLL is left out")
        break()
    endif()
endforeach()
set(FF_LICENSE "${FF_DIR}/COPYING.LGPLv2.1")
if(NOT EXISTS "${FF_LICENSE}")
    file(DOWNLOAD "${FF_URL}/COPYING.LGPLv2.1" "${FF_LICENSE}" STATUS st TIMEOUT 60)
endif()

if(FF_OK)
    if(NOT FF_ANNOUNCED)
        message(STATUS "ATRAC: FFmpeg ${PSP2I_FFMPEG_TAG} decoder sources (LGPL-2.1+)")
        set(FF_ANNOUNCED TRUE CACHE INTERNAL "")
    endif()
    list(TRANSFORM FF_SOURCES PREPEND "${FF_DIR}/")
    add_library(psp2i_atrac SHARED ${FF_SOURCES} compat/ffcompat.c at3_export.c)
    # compat/ first: its config.h and framework headers stand in for FFmpeg's
    target_include_directories(psp2i_atrac PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/compat
        ${CMAKE_CURRENT_SOURCE_DIR}/compat/libavutil ${CMAKE_CURRENT_SOURCE_DIR}/compat/libavcodec ${FF_DIR} ${FF_DIR}/libavcodec)
    target_compile_definitions(psp2i_atrac PRIVATE HAVE_AV_CONFIG_H)
    if(MSVC)
        target_compile_options(psp2i_atrac PRIVATE /W0)
        target_compile_definitions(psp2i_atrac PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
    endif()
    if(NOT WIN32)
        target_link_libraries(psp2i_atrac PRIVATE m)
    endif()
    # In Release/ or Debug/ of the build tree.
    set_target_properties(psp2i_atrac PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/Release
        RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/Debug)
    # The LGPL text, the source note and the DLL's complete source, next to the DLL.
    set(FF_NOTE "${CMAKE_CURRENT_BINARY_DIR}/psp2i_atrac.txt")
    file(WRITE "${FF_NOTE}"
"psp2i_atrac.dll -- ATRAC3 / ATRAC3plus audio decoding

This DLL is FFmpeg's ATRAC3 and ATRAC3plus decoder (FFmpeg release
${PSP2I_FFMPEG_TAG}, https://github.com/FFmpeg/FFmpeg/tree/${PSP2I_FFMPEG_TAG}),
built with this project's own small compatibility layer and interface
(the psp2i_atrac repository, which builds it). All of it is licensed under the GNU Lesser
General Public License, version 2.1 or later (COPYING.LGPLv2.1).

Its complete source -- FFmpeg's files, the compatibility layer and interface,
and the build script -- is in psp2i_atrac-source.zip next to this file, with
build instructions in its README.txt. You may change it and replace this DLL
with your own build: it is loaded by name at run time and only the functions
exported by at3_export.c are used.
")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ff_files.txt" "${FF_FILES}")
    add_custom_command(TARGET psp2i_atrac POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:psp2i_atrac>/licenses
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${FF_NOTE} $<TARGET_FILE_DIR:psp2i_atrac>/licenses/psp2i_atrac.txt)
    if(EXISTS "${FF_LICENSE}")
        add_custom_command(TARGET psp2i_atrac POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${FF_LICENSE} $<TARGET_FILE_DIR:psp2i_atrac>/licenses/COPYING.LGPLv2.1)
    endif()
    # The source zip, made on every build (it is small), so it always matches
    # the DLL: see pack_source.cmake.
    add_custom_target(psp2i_atrac_source
        COMMAND ${CMAKE_COMMAND} -DFF_DIR=${FF_DIR} -DFF_LIST=${CMAKE_CURRENT_BINARY_DIR}/ff_files.txt
            -DFF_TAG=${PSP2I_FFMPEG_TAG} -DSRC=${CMAKE_CURRENT_SOURCE_DIR}
            -DSTAGE=${CMAKE_CURRENT_BINARY_DIR}/source_stage
            -DOUT=$<TARGET_FILE_DIR:psp2i_atrac>/licenses/psp2i_atrac-source.zip
            -P ${CMAKE_CURRENT_SOURCE_DIR}/pack_source.cmake
        VERBATIM)
    add_dependencies(psp2i_atrac_source psp2i_atrac)
endif()
