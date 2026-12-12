// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2019 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstring>
#include <limits>

#include "common/assert.h"
#include "common/logging.h"
#include "video_core/engines/engine_upload.h"
#include "video_core/guest_memory.h"
#include "video_core/memory_manager.h"
#include "video_core/rasterizer_interface.h"
#include "video_core/textures/decoders.h"

import common;
import common.alignment;
import common.memory;

namespace Tegra::Engines::Upload {

State::State(MemoryManager& memory_manager_, Registers& regs_)
    : regs{regs_}, memory_manager{memory_manager_} {}

State::~State() = default;

void State::BindRasterizer(VideoCore::RasterizerInterface* rasterizer_) {
    rasterizer = rasterizer_;
}

void State::ProcessExec(const bool is_linear_) {
    write_offset = 0;
    is_linear = is_linear_;
    // Each line of inline data starts on a 32-bit boundary.
    const u64 requested_size =
        Common::AlignUp(u64{regs.line_length_in}, sizeof(u32)) * regs.line_count;
    if (requested_size > (std::numeric_limits<u32>::max)()) {
        LOG_ERROR(HW_GPU, "Inline upload size exceeds the supported range: {}", requested_size);
        copy_size = 0;
        inner_buffer.resize_destructive(0);
        return;
    }
    copy_size = static_cast<u32>(requested_size);
    inner_buffer.resize_destructive(copy_size);
}

void State::ProcessData(const u32* data, size_t num_data) {
    if (write_offset >= copy_size || num_data == 0) {
        return;
    }
    const size_t remaining = copy_size - write_offset;
    const size_t words = (std::min)(num_data, (remaining + sizeof(u32) - 1) / sizeof(u32));
    const size_t sub_copy_size = (std::min)(words * sizeof(u32), remaining);

    const std::span<const u8> read_buffer(reinterpret_cast<const u8*>(data), sub_copy_size);
    if (write_offset == 0 && sub_copy_size == copy_size) {
        write_offset = copy_size;
        ProcessData(read_buffer);
        return;
    }

    // An upload can span multiple methods and GPFIFO entries. Accumulate each fragment
    // at its byte offset instead of copying the full transfer from every fragment.
    std::memcpy(inner_buffer.data() + write_offset, read_buffer.data(), sub_copy_size);
    write_offset += static_cast<u32>(sub_copy_size);
    if (write_offset == copy_size) {
        ProcessData(inner_buffer);
    }
}

void State::ProcessData(std::span<const u8> read_buffer) {
    const GPUVAddr address{regs.dest.Address()};
    const u32 src_pitch = Common::AlignUp(regs.line_length_in, sizeof(u32));
    if (is_linear) {
        for (size_t line = 0; line < regs.line_count; ++line) {
            const GPUVAddr dest_line = address + line * regs.dest.pitch;
            std::span<const u8> buffer(read_buffer.data() + line * src_pitch, regs.line_length_in);
            rasterizer->AccelerateInlineToMemory(dest_line, regs.line_length_in, buffer);
        }
    } else {
        u32 width = regs.dest.width;
        u32 x_elements = regs.line_length_in;
        u32 x_offset = regs.dest.x;
        const u32 bpp_shift = Common::FoldRight(
            4U, [](u32 x, u32 y) { return (std::min)(x, static_cast<u32>(std::countr_zero(y))); },
            width, x_elements, x_offset, static_cast<u32>(address));
        width >>= bpp_shift;
        x_elements >>= bpp_shift;
        x_offset >>= bpp_shift;
        const u32 bytes_per_pixel = 1U << bpp_shift;
        const std::size_t dst_size = Tegra::Texture::CalculateSize(
            true, bytes_per_pixel, width, regs.dest.height, regs.dest.depth,
            regs.dest.BlockHeight(), regs.dest.BlockDepth());

        Tegra::Memory::GpuGuestMemoryScoped<u8,
                                            Tegra::Memory::GuestMemoryFlags::SafeReadCachedWrite>
            tmp(memory_manager, address, dst_size, &tmp_buffer);

        Tegra::Texture::SwizzleSubrect(tmp, read_buffer, bytes_per_pixel, width, regs.dest.height,
                                       regs.dest.depth, x_offset, regs.dest.y, x_elements,
                                       regs.line_count, regs.dest.BlockHeight(),
                                       regs.dest.BlockDepth(), src_pitch);
    }
}

} // namespace Tegra::Engines::Upload
