# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# SPDX-FileCopyrightText: 2018 yuzu Emulator Project SPDX-License-Identifier:
# GPL-2.0-or-later

if(DEFINED ENV{AZURECIREPO})
    set(BUILD_REPOSITORY $ENV{AZURECIREPO})
endif()
if(DEFINED ENV{TITLEBARFORMATIDLE})
    set(TITLE_BAR_FORMAT_IDLE $ENV{TITLEBARFORMATIDLE})
endif()
if(DEFINED ENV{TITLEBARFORMATRUNNING})
    set(TITLE_BAR_FORMAT_RUNNING $ENV{TITLEBARFORMATRUNNING})
endif()
if(DEFINED ENV{DISPLAYVERSION})
    set(DISPLAY_VERSION $ENV{DISPLAYVERSION})
endif()

include(GenerateSCMRev)

add_library(common STATIC
    # TODO: convert assert to a module
    assert.cpp
    assert.h
    common_funcs.h
    controller_console_state.cpp
    demangle.cpp
    device_power_state.cpp
    dynamic_library.cpp
    error.cpp

    frontend/emu_window.cpp
    frontend/framebuffer_layout.cpp

    fs/file.cpp
    fs/fs.cpp
    fs/fs_util.cpp
    fs/path_util.cpp
    fs/ryujinx_compat.cpp
    fs/symlink.cpp

    hash/cityhash.cpp
    hex_util.cpp
    logging.cpp
    logging.h
    memory/address_space.cpp
    memory/address_space.inc
    memory/heap_tracker.cpp
    memory/host_memory.cpp
    memory/memory_detect.cpp
    memory/multi_level_page_table.cpp
    memory/page_table.cpp
    memory/sparse_large_vector.cpp
    overlay_panels.cpp
    param_package.cpp
    range/range_sets.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/scm_rev.cpp
    scope_exit.h
    stb.cpp
    stb.h
    time/steady_clock.cpp
    stream.cpp
    string_util.cpp
    adpf.cpp
    adpf.h
    time/time_zone.cpp
    random.cpp
    result.h
    vector_math.cpp
    cpu_features.cpp

    net/net.cpp

    thread/fiber.cpp
    thread/thread.cpp

    uuid/uuid.cpp

    settings/settings.cpp
    settings/settings_common.cpp
    settings/settings_input.cpp

    compression/lz4_compression.cpp
    compression/zstd_compression.cpp)

# module sources
target_sources(common PUBLIC FILE_SET common_modules
    TYPE CXX_MODULES FILES
    module.ixx

    # common.fs
    fs/file.ixx
    fs/fs.ixx
    fs/fs_module.ixx
    fs/fs_paths.ixx
    fs/fs_types.ixx
    fs/fs_util.ixx
    fs/path_util.ixx
    fs/ryujinx_compat.ixx
    fs/symlink.ixx

    # common.compression
    compression/zstd_compression.ixx
    compression/lz4_compression.ixx
    compression/compression_module.ixx

    # common.thread
    thread/bounded_threadsafe_queue.ixx
    thread/fiber.ixx
    thread/threadsafe_queue.ixx
    thread/thread_queue_list.ixx
    thread/thread_worker.ixx
    thread/thread.ixx
    thread/thread_module.ixx

    # common.uuid
    uuid/uuid.ixx

    # common.logging
    logging.ixx

    # common.settings
    settings/settings.ixx
    settings/settings_common.ixx
    settings/settings_enums.ixx
    settings/settings_input.ixx
    settings/settings_setting.ixx
    settings/settings_module.ixx

    # common.net
    net/net.ixx

    # common.container
    container/container_module.ixx
    container/container_hash.ixx
    container/intrusive_list.ixx
    container/intrusive_red_black_tree.ixx
    container/lru_cache.ixx
    container/parent_of_member.ixx
    container/ring_buffer.ixx
    container/slot_vector.ixx
    container/tree.ixx
    container/unordered_map.ixx
    container/unordered_set.ixx

    # common.scm
    scm_rev.ixx

    # common.bit
    bit/bit_field.ixx
    bit/bit_util.ixx
    bit/bit_module.ixx

    # common.endian
    swap.ixx

    # common.alignment
    alignment.ixx

    # common.hash
    hash/cityhash.ixx
    hash/hash.ixx
    hash/hash_module.ixx

    # common.range
    range/range_map.ixx
    range/range_module.ixx
    range/range_mutex.ixx
    range/range_sets.ixx

    # common.memory
    memory/address_space.ixx
    memory/guest_memory.ixx
    memory/guest_memory_access.ixx
    memory/heap_tracker.ixx
    memory/host_memory.ixx
    memory/memory_detect.ixx
    memory/memory_module.ixx
    memory/multi_level_page_table.ixx
    memory/page_table.ixx
    memory/scratch_buffer.ixx
    memory/sparse_large_vector.ixx

    # common.time
    time/steady_clock.ixx
    time/time_module.ixx
    time/time_zone.ixx

    # common.nvnflinger
    nvnflinger/enums.ixx
    nvnflinger/fence.ixx
    nvnflinger/hwc_layer.ixx
    nvnflinger/nvdata.ixx
    nvnflinger/nvnflinger_module.ixx

    # common.frontend
    frontend/emu_window.ixx
    frontend/framebuffer_layout.ixx
    frontend/graphics_context.ixx
    frontend/frontend_module.ixx

    # common
    algorithm.ixx
    atomic_ops.ixx
    concepts.ixx
    controller_console_state.ixx
    cpu_features.ixx
    demangle.ixx
    device_power_state.ixx
    div_ceil.ixx
    dynamic_library.ixx
    elf.ixx
    error.ixx
    fixed_point.ixx
    hex_util.ixx
    inherit.ixx
    input.ixx
    literals.ixx
    math_util.ixx
    overflow.ixx
    overlay_panels.ixx
    param_package.ixx
    point.ixx
    pseudo_handle.ixx
    random.ixx
    stream.ixx
    string_util.ixx
    tiny_mt.ixx
    unique_function.ixx
    vector_math.ixx
    web_result.ixx)

target_sources(common PRIVATE FILE_SET common_private_modules
    TYPE CXX_MODULES FILES memory/free_region_manager.ixx)

# used by zbic and common
add_library(common_types STATIC)
target_sources(common_types PUBLIC FILE_SET CXX_MODULES FILES
    types/common_types.ixx
    types/typed_address.ixx
    types/uint128.ixx
    types/types_module.ixx)

target_link_libraries(common_types PUBLIC Threads::Threads)

# broken libc++ header abi tags
include(CheckCXXSymbolExists)

check_cxx_symbol_exists(_LIBCPP_VERSION "version" HAS_LIBCXX)

if(HAS_LIBCXX)
    target_compile_definitions(common_types PUBLIC _LIBCPP_NO_ABI_TAG)
endif()

target_link_libraries(common PUBLIC common_types)

# separate zbic to not leak its zstd impl into common
add_library(zbic_compression STATIC compression/zbic_compression.cpp)
target_sources(zbic_compression PUBLIC FILE_SET zbic_compression_modules
    TYPE CXX_MODULES FILES compression/zbic_compression.ixx)

target_link_libraries(zbic_compression PUBLIC common_types PRIVATE zbic::zbic)
target_compile_options(zbic_compression PRIVATE
    "$<$<CXX_COMPILER_ID:Clang,GNU>:-Wno-unused-function;-Wno-missing-declarations;-Wno-shadow>")

target_link_libraries(common INTERFACE zbic_compression)

if(WIN32)
    target_sources(common PRIVATE windows/timer_resolution.cpp)

    target_sources(common PUBLIC FILE_SET common_modules
        TYPE CXX_MODULES FILES windows/timer_resolution.ixx)

    target_link_libraries(common PRIVATE ntdll)
endif()

if(NOT WIN32)
    # common.signal
    target_sources(common PRIVATE signal_chain.cpp)

    target_sources(common PUBLIC FILE_SET common_modules
        TYPE CXX_MODULES FILES signal_chain.ixx)
endif()

if(ANDROID)
    target_sources(common PUBLIC
        fs/fs_android.cpp
        android/android_common.cpp
        android/id_cache.cpp)

    target_sources(common PUBLIC FILE_SET common_modules
        TYPE CXX_MODULES FILES fs/fs_android.ixx

        # common.android
        android/android_common.ixx
        android/id_cache.ixx
        android/android_module.ixx)
endif()

if(ARCHITECTURE_x86_64)
    target_sources(
        common
        PRIVATE
        x64/rdtsc.cpp
        x64/rdtsc.h
        x64/xbyak.h)
    target_link_libraries(common PRIVATE xbyak::xbyak)
endif()

if(MSVC)
    target_compile_definitions(
        common
        PRIVATE # The standard library doesn't provide any replacement for codecvt
        # yet so we can disable this deprecation warning for the time being.
        _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
    target_compile_options(
        common
        PRIVATE /we4242 # 'identifier': conversion from 'type1' to 'type2', possible
        # loss of data
        /we4254 # 'operator': conversion from 'type1:field_bits' to
        # 'type2:field_bits', possible loss of data
        /we4800 # Implicit conversion from 'type' to bool. Possible
        # information loss
    )
else()
    set_source_files_properties(
        stb.cpp
        PROPERTIES
        COMPILE_OPTIONS
        "-Wno-implicit-fallthrough;-Wno-missing-declarations;-Wno-missing-field-initializers")

    # Get around GCC failing with intrinsics in Debug
    if(CXX_GCC AND CMAKE_BUILD_TYPE MATCHES "Debug")
        set_property(
            SOURCE stb.cpp
            APPEND
            PROPERTY COMPILE_OPTIONS ";-O2")
    endif()
endif()

if(CXX_CLANG AND NOT MSVC)
    target_compile_options(common PUBLIC
        $<$<COMPILE_LANGUAGE:C,CXX>:-fsized-deallocation>
        $<$<COMPILE_LANGUAGE:C,CXX>:-Wunreachable-code-aggressive>
        $<$<COMPILE_LANGUAGE:C,CXX>:-Wno-c2y-extensions>)

    target_compile_options(zbic_compression PUBLIC
        $<$<COMPILE_LANGUAGE:C,CXX>:-fsized-deallocation>)

    target_compile_options(common_types PUBLIC
        $<$<COMPILE_LANGUAGE:C,CXX>:-fsized-deallocation>)
endif()

if (BOOST_NO_HEADERS)
    target_link_libraries(common PUBLIC Boost::algorithm Boost::heap Boost::icl Boost::pool Boost::asio)
else()
    target_link_libraries(common PUBLIC Boost::headers)
endif()
target_link_libraries(common PRIVATE OpenSSL::SSL hydro::carbon jacinth::jacinth)
target_link_libraries(common PUBLIC Boost::filesystem Boost::context)

if (lz4_ADDED)
    target_include_directories(common PRIVATE ${lz4_SOURCE_DIR}/lib)
endif()

target_link_libraries(common PUBLIC stb::headers Threads::Threads)
target_link_libraries(common PRIVATE lz4::lz4 zstd::zstd)

# Please refer to src/common/demangle.cpp
if (WIN32)
    target_link_libraries(common PRIVATE LLVM::Demangle)
endif()

if(ANDROID)
    # For ASharedMemory_create
    target_link_libraries(common PRIVATE android)
endif()

# GCC module support is incomplete, GMF includes can leak when mixed with traditional includes
# this is a <<HIGHLY>> TEMPORARY workaround
# tbh the solution to these problems is to just use import std lmao
if (CXX_GCC)
    target_precompile_headers(common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/pch.h)
    ModulePCH(common ${CMAKE_CURRENT_BINARY_DIR}/scm_rev.cpp)

    # GCC LTO drops the vtable for BasicSetting when emitted from this partition.
    set_property(SOURCE settings/settings_common.ixx APPEND PROPERTY COMPILE_OPTIONS -fno-lto)
endif()

create_target_directory_groups(common)
