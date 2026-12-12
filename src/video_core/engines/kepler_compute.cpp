// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2018 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <bitset>
#include "common/assert.h"
#include "common/logging.h"
#include "video_core/engines/kepler_compute.h"
#include "video_core/engines/maxwell_3d.h"
#include "video_core/host.h"
#include "video_core/memory_manager.h"
#include "video_core/rasterizer_interface.h"
#include "video_core/textures/decoders.h"

namespace Tegra::Engines {

KeplerCompute::KeplerCompute(MemoryManager& memory_manager_)
    : memory_manager{memory_manager_}
    , upload_state{memory_manager, regs.upload}
{
    execution_mask.reset();
    execution_mask[KEPLER_COMPUTE_REG_INDEX(exec_upload)] = true;
    execution_mask[KEPLER_COMPUTE_REG_INDEX(data_upload)] = true;
    execution_mask[KEPLER_COMPUTE_REG_INDEX(launch)] = true;
}

KeplerCompute::~KeplerCompute() = default;

void KeplerCompute::BindRasterizer(VideoCore::RasterizerInterface* rasterizer_) {
    rasterizer = rasterizer_;
    upload_state.BindRasterizer(rasterizer);
}

void KeplerCompute::ConsumeSinkImpl(VideoCore::Host& system) {
    for (auto [method, value] : method_sink) {
        regs.reg_array[method] = value;
    }
    method_sink.clear();
}

void KeplerCompute::CallMethod(VideoCore::Host& system, u32 method, u32 method_argument,
                               [[maybe_unused]] bool is_last_call) {
    ASSERT_MSG(method < Regs::NUM_REGS, "Invalid KeplerCompute register, increase the size of the Regs structure");

    regs.reg_array[method] = method_argument;

    switch (method) {
    case KEPLER_COMPUTE_REG_INDEX(exec_upload): {
        upload_state.ProcessExec(regs.exec_upload.linear != 0);
        break;
    }
    case KEPLER_COMPUTE_REG_INDEX(data_upload): {
        ProcessDataUpload(&method_argument, 1);
        break;
    }
    case KEPLER_COMPUTE_REG_INDEX(launch): {
        ProcessLaunch();
        break;
    }
    default:
        break;
    }
}

void KeplerCompute::CallMultiMethod(VideoCore::Host& system, u32 method, const u32* base_start, u32 amount, u32 methods_pending) {
    switch (method) {
    case KEPLER_COMPUTE_REG_INDEX(data_upload):
        ProcessDataUpload(base_start, amount);
        return;
    default:
        for (u32 i = 0; i < amount; i++) {
            CallMethod(system, method, base_start[i], methods_pending - i <= 1);
        }
        break;
    }
}

void KeplerCompute::ProcessDataUpload(const u32* data, u32 num_words) {
    const size_t size =
        (std::min)(size_t{num_words} * sizeof(u32), size_t{upload_state.GetRemainingSize()});
    if (size == 0) {
        return;
    }
    const GPUVAddr write_offset = upload_state.GetUploadSize() - upload_state.GetRemainingSize();
    uploads.push_back(UploadInfo{
        .exec_address = upload_state.ExecTargetAddress() + write_offset,
        .upload_address = current_dma_segment,
        .copy_size = size,
        .was_dirty =
            current_dma_segment != 0 && memory_manager.IsMemoryDirty(current_dma_segment, size),
    });
    upload_state.ProcessData(data, num_words);
}

void KeplerCompute::ProcessLaunch() {
    indirect_compute = std::nullopt;
    const GPUVAddr launch_desc_loc = regs.launch_desc_loc.Address();
    for (const auto& data : uploads) {
        if (data.exec_address < launch_desc_loc) {
            continue;
        }
        const GPUVAddr offset = data.exec_address - launch_desc_loc;
        if (offset < sizeof(LaunchParams) && offset / sizeof(u32) == LAUNCH_REG_INDEX(grid_dim_x)) {
            const bool source_dirty =
                data.upload_address != 0 &&
                memory_manager.IsMemoryDirty(data.upload_address, data.copy_size);
            if (data.was_dirty || source_dirty) {
                indirect_compute = data.upload_address;
            }
        }
    }
    uploads.clear();
    memory_manager.ReadBlockUnsafe(launch_desc_loc, &launch_description,
                                   sizeof(launch_description));
    if (!indirect_compute &&
        (launch_description.grid_dim_x == 0 || launch_description.grid_dim_y == 0 ||
         launch_description.grid_dim_z == 0)) {
        return;
    }
    rasterizer->DispatchCompute();
}

Texture::TICEntry KeplerCompute::GetTICEntry(u32 tic_index) const {
    const GPUVAddr tic_address_gpu{regs.tic.Address() + tic_index * sizeof(Texture::TICEntry)};

    Texture::TICEntry tic_entry;
    memory_manager.ReadBlockUnsafe(tic_address_gpu, &tic_entry, sizeof(Texture::TICEntry));
    return tic_entry;
}

Texture::TSCEntry KeplerCompute::GetTSCEntry(u32 tsc_index) const {
    const GPUVAddr tsc_address_gpu{regs.tsc.Address() + tsc_index * sizeof(Texture::TSCEntry)};

    Texture::TSCEntry tsc_entry;
    memory_manager.ReadBlockUnsafe(tsc_address_gpu, &tsc_entry, sizeof(Texture::TSCEntry));
    return tsc_entry;
}

} // namespace Tegra::Engines
