# SPDX-FileCopyrightText: Copyright 2026 crueter
# SPDX-License-Identifier: MIT

# Modified from Jacinth:
# https://github.com/crueter/jacinth/blob/master/cmake/CompilerChecks.cmake

set(ver ${CMAKE_CXX_COMPILER_VERSION})
set(id ${CMAKE_CXX_COMPILER_ID})

# must use a supported generator
if (NOT (CMAKE_GENERATOR MATCHES "^Visual Studio" OR
    CMAKE_GENERATOR MATCHES "Ninja"))
    message(FATAL_ERROR "You must use the Visual Studio or Ninja generator "
        "for C++20 module support.")
endif()

# AppleClang is entirely unsupported
if (id MATCHES "AppleClang")
    message(FATAL_ERROR "AppleClang is unsupported. Use Homebrew's Clang "
        "(brew install llvm) instead.")
endif()

# GCC must be 16+
if (id MATCHES "GNU" AND ver VERSION_LESS 16)
    message(FATAL_ERROR "Unsupported GCC version ${ver}. Only 16 and up "
        "are supported.")
endif()

# Clang must be 19+
if (id MATCHES "Clang")
    if(ver VERSION_LESS 19)
        message(FATAL_ERROR "Unsupported Clang version ${ver}. Only 19 and "
            "up are supported.")
    endif()

    # clang-cl
    # https://cmake.org/cmake/help/v4.4/release/4.4.html
    if (MSVC)
        # doesn't support Visual Studio
        if (CMAKE_GENERATOR MATCHES "^Visual Studio")
            message(FATAL_ERROR "clang-cl does not support the Visual Studio "
                "generator when C++20 modules are enabled. Use Ninja instead.")
        endif()

        # requires CMake 4.4 to scan for modules
        if (CMAKE_VERSION VERSION_LESS 4.4)
            message(FATAL_ERROR "clang-cl requires CMake 4.4 or newer for "
                "C++20 module support")
        endif()

        # and must be >=23
        if (ver VERSION_LESS 23)
            message(FATAL_ERROR "clang-cl must be version 23 or greater. Please update LLVM "
                "at https://github.com/llvm/llvm-project/releases.")
        endif()
    endif()
endif()

# MSVC must be 2026+ (19.50+)
# if (id MATCHES "MSVC" AND ver VERSION_LESS 19.50)
#     message(FATAL_ERROR "Unsupported MSVC version ${ver}. Only 2026 and "
#         "up (19.50+) are supported.")
# endif()

# MSVC is presently unsupported
if (id MATCHES "MSVC" AND NOT I_WANT_A_BROKEN_MSVC_BUILD)
    message(FATAL_ERROR "The MSVC frontend is unsupported. If you want to bypass this anyways, pass "
        "-DI_WANT_A_BROKEN_MSVC_BUILD=ON to the command line, or switch to clang-cl.")
endif()

# MinGW must use UCRT and POSIX threads
if (MINGW)
    include(CheckCSourceCompiles)
    check_c_source_compiles("
        #include <stdio.h>
        #ifndef _UCRT
        #error UCRT is not enabled
        #endif
        int main(void){return 0;}" MINGW_USES_UCRT)

    if (NOT MINGW_USES_UCRT)
        message(FATAL_ERROR "MSVCRT is no longer supported. Ensure your MinGW toolchain targets the UCRT.")
    endif()

    check_c_source_compiles("
        #include <pthread.h>
        #ifndef __WINPTHREADS_VERSION
        #error not posix threads
        #endif
        int main(void){return 0;}" MINGW_USES_POSIX_THREADS)

    if (NOT MINGW_USES_POSIX_THREADS)
        message(FATAL_ERROR "WIN32 threads are not supported. Ensure your MinGW toolchain uses POSIX threads "
            "(you may need to install winpthread or similar).")
    endif()
endif()
