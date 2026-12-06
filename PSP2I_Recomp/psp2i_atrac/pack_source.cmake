# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright (C) 2026 zmbkilla
# Part of psp2i_atrac; GNU Lesser General Public License 2.1 or later (COPYING.LGPLv2.1).
#
# pack_source.cmake -- psp2i_atrac.dll's complete source as one zip, which
# ships next to the DLL (licenses/psp2i_atrac-source.zip), as the LGPL asks:
#
#   psp2i_atrac-source/
#     README.txt          how to build it
#     CMakeLists.txt      builds the DLL from the folders below
#     COPYING.LGPLv2.1    the licence
#     atrac_dll/          this project's interface, compatibility layer and build script
#     ffmpeg-<tag>/       FFmpeg's files, as downloaded from its release tag
#
# cmake -DFF_DIR=... -DFF_LIST=<file listing FFmpeg's files> -DFF_TAG=n5.1.4
#       -DSRC=<this repository> -DSTAGE=<scratch folder> -DOUT=<zip> -P pack_source.cmake

foreach(v FF_DIR FF_LIST FF_TAG SRC STAGE OUT)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "pack_source.cmake: ${v} not given")
    endif()
endforeach()

set(root "${STAGE}/psp2i_atrac-source")
file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${root}/atrac_dll" "${root}/ffmpeg-${FF_TAG}")

file(READ "${FF_LIST}" ff_files)
foreach(f ${ff_files})
    get_filename_component(d "${f}" DIRECTORY)
    file(COPY "${FF_DIR}/${f}" DESTINATION "${root}/ffmpeg-${FF_TAG}/${d}")
endforeach()
file(COPY "${FF_DIR}/COPYING.LGPLv2.1" DESTINATION "${root}")
file(COPY "${FF_DIR}/COPYING.LGPLv2.1" DESTINATION "${root}/ffmpeg-${FF_TAG}")   # where the build script looks
file(COPY "${SRC}/CMakeLists.txt" "${SRC}/pack_source.cmake" "${SRC}/at3_export.c" "${SRC}/compat"
     DESTINATION "${root}/atrac_dll")

file(WRITE "${root}/CMakeLists.txt"
"# Builds psp2i_atrac.dll from this folder alone (no download): see README.txt.
cmake_minimum_required(VERSION 3.16)
project(psp2i_atrac C)
set(PSP2I_FFMPEG_TAG \"${FF_TAG}\" CACHE STRING \"\")
set(PSP2I_FFMPEG_DIR \"\${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg-${FF_TAG}\")
add_subdirectory(atrac_dll)
")
file(WRITE "${root}/README.txt"
"psp2i_atrac.dll -- complete source

An ATRAC3 / ATRAC3plus audio decoder DLL. Everything here is under the GNU Lesser General Public License,
version 2.1 or later (COPYING.LGPLv2.1):

  ffmpeg-${FF_TAG}/   FFmpeg's own files, unchanged, from FFmpeg's release tag
                     ${FF_TAG}: https://github.com/FFmpeg/FFmpeg/tree/${FF_TAG}
  atrac_dll/         the DLL's own interface (at3_export.c), its
                     small stand-ins for the parts of FFmpeg's framework the
                     decoder uses (compat/), and the build script.

To build (CMake 3.16 or newer and a C compiler, e.g. Visual Studio):

  cmake -S . -B build
  cmake --build build --config Release

The DLL is then build/Release/psp2i_atrac.dll (or build/psp2i_atrac.dll for
single-configuration generators). It can replace the shipped DLL: it is
loaded by name and only the functions that at3_export.c exports are used.
")

get_filename_component(out_dir "${OUT}" DIRECTORY)
file(MAKE_DIRECTORY "${out_dir}")
execute_process(COMMAND ${CMAKE_COMMAND} -E tar cf "${OUT}" --format=zip psp2i_atrac-source
                WORKING_DIRECTORY "${STAGE}" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "pack_source.cmake: could not write ${OUT}")
endif()
