# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# basic setup
set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# compilers
set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_EXE_LINKER clang)
set(CMAKE_OBJC_COMPILER clang)
set(CMAKE_OBJCXX_COMPILER clang++)
set(CMAKE_ASM_COMPILER clang)

# target macos
foreach(lang C CXX OBJC OBJCXX ASM)
    set(CMAKE_${lang}_COMPILER_TARGET "aarch64-apple-macosx")
endforeach()

# you should define an XMAC_PATH
if (NOT DEFINED CMAKE_SYSROOT AND NOT DEFINED XMAC_PATH)
    message(FATAL_ERROR "Set XMAC_PATH to an installed xmac splat or greater.")
endif()

set(XMAC_PATH "${XMAC_PATH}" CACHE STRING "" FORCE)

if (NOT DEFINED CMAKE_SYSROOT)
    set(CMAKE_SYSROOT "${XMAC_PATH}/SDKs/MacOSX.sdk" CACHE STRING "" FORCE)
endif()

# osx setup
set(CMAKE_OSX_SYSROOT "${CMAKE_SYSROOT}" CACHE PATH "" FORCE)
# set(CMAKE_OSX_ARCHITECTURES "aarch64" CACHE STRING "" FORCE)
set(CMAKE_MACOSX_RPATH ON)

# flags
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld")

# use sdk libc++ headers
set(CMAKE_CXX_FLAGS_INIT "-stdlib++-isystem ${CMAKE_SYSROOT}/usr/include/c++/v1")
set(CMAKE_OBJCXX_FLAGS_INIT "-stdlib++-isystem ${CMAKE_SYSROOT}/usr/include/c++/v1")

# search programs in the host environment
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# search headers and libraries in the target environment
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(CMAKE_FIND_ROOT_PATH ${CMAKE_SYSROOT})

# use sysroot for pkgconfig
set(ENV{PKG_CONFIG_PATH} "${CMAKE_SYSROOT}/usr/lib/pkgconfig")
set(ENV{PKG_CONFIG_LIBDIR} "${CMAKE_SYSROOT}/usr/lib/pkgconfig")
set(ENV{PKG_CONFIG_SYSROOT_DIR} ${CMAKE_SYSROOT})

# frameworks
set(CMAKE_FRAMEWORK_PATH "${CMAKE_SYSROOT}/System/Library/Frameworks")

# apple moment
set(CPMUTIL_FORCE_BUNDLED ON)
set(YUZU_USE_BUNDLED_QT ON)
set(YUZU_STATIC_BUILD ON)

# can't reliably cross-comp for older macOS due to __isPlatformVersionAtLeast
set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0")