# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# SPDX-FileCopyrightText: 2023 yuzu Emulator Project
# SPDX-License-Identifier: GPL-2.0-or-later

add_library(frontend_common STATIC
    config.cpp
    content_manager.cpp
    firmware_manager.cpp
    data_manager.cpp
    settings_generator.cpp
    mod_manager.cpp)

target_sources(frontend_common PUBLIC FILE_SET frontend_common_modules
    TYPE CXX_MODULES FILES
    module.ixx

    config.ixx
    content_manager.ixx
    firmware_manager.ixx
    data_manager.ixx
    settings_generator.ixx
    mod_manager.ixx)

if (ENABLE_UPDATE_CHECKER)
    target_compile_definitions(frontend_common PRIVATE ENABLE_UPDATE_CHECKER)
    target_sources(frontend_common PRIVATE update_checker.cpp)
    target_sources(frontend_common PUBLIC FILE_SET frontend_common_modules
        TYPE CXX_MODULES FILES update_checker.ixx)
endif()

create_target_directory_groups(frontend_common)
target_link_libraries(frontend_common
    PUBLIC core SimpleIni::SimpleIni
    PRIVATE common Boost::headers)

ModulePCH(frontend_common)
