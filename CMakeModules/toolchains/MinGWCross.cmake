# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

set(CROSS_TARGET "x86_64" CACHE STRING "Cross-compilation architecture (aarch64 or x86_64)")
set(CROSS_COMPILER "gcc" CACHE STRING "Cross compiler type (gcc or clang)")

list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CROSS_TARGET CROSS_COMPILER)

# prefer explicit ucrt target if it exists
set(candidates
    ${CROSS_TARGET}-w64-mingw32ucrt-${CROSS_COMPILER}
    ${CROSS_TARGET}-w64-mingw32-${CROSS_COMPILER})

find_program(CMAKE_C_COMPILER NAMES ${candidates})
if (NOT CMAKE_C_COMPILER)
    message(FATAL_ERROR "No MinGW ${CROSS_COMPILER} installed (tried ${candidates})")
endif()

# now get prefix
get_filename_component(prefix "${CMAKE_C_COMPILER}" NAME)
string(REGEX REPLACE "-${CROSS_COMPILER}$" "" prefix "${prefix}")

# TODO: custom sysroot support
set(CMAKE_SYSROOT /usr/${prefix})

# Fedora moment
if (IS_DIRECTORY "${CMAKE_SYSROOT}/sys-root")
    set(CMAKE_SYSROOT "${CMAKE_SYSROOT}/sys-root")
    set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}/mingw")
else()
    set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}")
endif()

# cmake var setup
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR "${CROSS_TARGET}")

set(CMAKE_C_COMPILER_TARGET ${prefix})
set(CMAKE_CXX_COMPILER_TARGET ${prefix})
set(CMAKE_ASM_COMPILER_TARGET ${prefix})
set(CMAKE_RC_COMPILER "${prefix}-windres")

if (CROSS_COMPILER STREQUAL "gcc")
    set(CMAKE_CXX_COMPILER ${prefix}-g++)
elseif (CROSS_COMPILER STREQUAL "clang")
    set(CMAKE_CXX_COMPILER ${prefix}-clang++)
else()
    message(FATAL_ERROR "Unsupported cross compiler type ${CROSS_COMPILER}")
endif()

# search programs in the host environment
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# search headers and libraries in the target environment
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# use sysroot for pkgconfig
set(ENV{PKG_CONFIG_PATH} "${CMAKE_SYSROOT}/usr/lib/pkgconfig")
set(ENV{PKG_CONFIG_LIBDIR} "${CMAKE_SYSROOT}/usr/lib/pkgconfig")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_SYSROOT}")

# sanity checks
if (NOT IS_DIRECTORY ${CMAKE_SYSROOT})
    message(FATAL_ERROR "Invalid sysroot ${CMAKE_SYSROOT}. Double-check your CROSS_TARGET"
        "and ensure you have an installed MinGW sysroot.")
endif()
