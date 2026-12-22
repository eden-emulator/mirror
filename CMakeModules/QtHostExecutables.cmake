# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Set Qt6::{moc,uic,rcc} to use the host executables when cross-compiling

foreach(exe moc rcc uic)
    if(TARGET Qt6::${exe})
        set(candidates "${exe}" "libexec/${exe}" "bin/${exe}")

        foreach(candidate ${candidates})
            if (EXISTS "${QT_HOST_PATH}/${candidate}")
                set(${exe}_path "${QT_HOST_PATH}/${candidate}")
                break()
            endif()
        endforeach()

        if(NOT DEFINED ${exe}_path)
            message(FATAL_ERROR "No ${exe} found in Qt host path ${QT_HOST_PATH}. Ensure QT_HOST_PATH "
                "is set to the path of a valid installation of Qt, and it has ${exe} within it.")
        endif()

        # must be set for all configs to override Qt's configurations
        set_target_properties(Qt6::${exe} PROPERTIES
            IMPORTED_LOCATION "${${exe}_path}"
            IMPORTED_LOCATION_DEBUG "${${exe}_path}"
            IMPORTED_LOCATION_RELEASE "${${exe}_path}"
            IMPORTED_LOCATION_RELWITHDEBINFO "${${exe}_path}"
            IMPORTED_LOCATION_MINSIZEREL "${${exe}_path}")

        # set CMAKE_AUTO{MOC,RCC,UIC}_EXECUTABLE vars
        string(TOUPPER "${exe}" upper_exe)

        # cmake moment
        set(CMAKE_AUTO${upper_exe}_EXECUTABLE "${${exe}_path}" CACHE STRING "" FORCE)
    endif()
endforeach()
