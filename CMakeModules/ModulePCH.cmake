# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Disable PCH for modules and corresponding srcs
function(ModulePCH target)
    get_target_property(target_sources ${target} SOURCES)

    get_target_property(sets ${target} CXX_MODULE_SETS)

    foreach(fs ${sets})
        get_target_property(files ${target} CXX_MODULE_SET_${fs})
        if(files)
            list(APPEND module_files ${files})
        endif()
    endforeach()

    if(NOT module_files)
        return()
    endif()

    foreach(mod_file ${module_files})
        list(APPEND skip ${mod_file})

        get_filename_component(mod_dir ${mod_file} DIRECTORY)
        get_filename_component(mod_name ${mod_file} NAME_WE)

        if(mod_dir)
            set(base_path "${mod_dir}/${mod_name}")
        else()
            set(base_path "${mod_name}")
        endif()

        # also disable for corresponding src file
        set(src_file "${base_path}.cpp")
        if(${src_file} IN_LIST target_sources OR EXISTS "${src_file}")
            list(APPEND skip ${src_file})
        endif()
    endforeach()

    if(skip)
        set_source_files_properties(${skip} ${ARGN} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    endif()
endfunction()