# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Set Qt6::{moc,uic,rcc} to use the host executables when cross-compiling

foreach(exe moc rcc uic)
    if(TARGET Qt6::${exe})
        message(STATUS "Target: ${exe}")
        get_target_property(${exe}_path Qt6::${exe} IMPORTED_LOCATION)

        set(root_path "${QT_HOST_PATH}/${exe}")
        set(libexec_path "${QT_HOST_PATH}/libexec/${exe}")
        set(bin_path "${QT_HOST_PATH}/libexec/${exe}")

        # set CMAKE_AUTO{MOC,RCC,UIC}_EXECUTABLE vars
        string(TOUPPER "${exe}" upper_exe)

        if (EXISTS "${libexec_path}")
            set_target_properties(Qt6::${exe} PROPERTIES IMPORTED_LOCATION "${libexec_path}")

            # cmake moment
            set(CMAKE_AUTO${upper_exe}_EXECUTABLE "${libexec_path}" CACHE STRING "" FORCE)
        elseif(EXISTS "${bin_path}")
            set_target_properties(Qt6::${exe} PROPERTIES IMPORTED_LOCATION "${bin_path}")

            # cmake moment
            set(CMAKE_AUTO${upper_exe}_EXECUTABLE "${bin_pathexe}" CACHE STRING "" FORCE)
        elseif(EXISTS "${root_path}")
            set_target_properties(Qt6::${exe} PROPERTIES IMPORTED_LOCATION "${root_path}")

            # cmake moment
            set(CMAKE_AUTO${upper_exe}_EXECUTABLE "${root_path}" CACHE STRING "" FORCE)
        else()
            message(FATAL_ERROR "No ${exe} found in Qt host path ${QT_HOST_PATH}. Ensure QT_HOST_PATH
                is set to the path of a valid installation of Qt, and it has ${exe} within it.")
        endif()

        get_target_property(${exe}_path Qt6::${exe} IMPORTED_LOCATION)
        message(STATUS "  Path: ${${exe}_path}")
    endif()
endforeach()
