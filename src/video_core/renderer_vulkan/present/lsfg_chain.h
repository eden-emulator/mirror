// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <functional>
#include <span>
#include <string>

#include "video_core/renderer_vulkan/present/lsfg_common.h"

import common.types;

namespace Vulkan {

class Device;
class LsfgShaders;

constexpr size_t LSFG_FRAMES = 2;
constexpr size_t LSFG_HISTORY = 3;
constexpr size_t LSFG_SOURCE_PERIOD = LSFG_FRAMES * LSFG_HISTORY;
constexpr size_t LSFG_LEVELS = 7;
constexpr size_t LSFG_BETA_LEVELS = 6;
constexpr size_t LSFG_DELTA_LEVELS = 3;

struct LsfgBinding {
    VkDescriptorType type;
    u32 count;
};

constexpr std::array LSFG_BINDINGS = std::to_array<LsfgBinding>({
    {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLER, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLER, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLER, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_BETA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_BETA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, LSFG_DELTA_LEVELS},
    {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
});

struct LsfgPushConstants {
    u32 first_iteration;
    u32 iteration;
};

class LsfgChain {
public:
    using DebugVisitor = std::function<void(const std::string&, const LsfgImage&)>;

    LsfgChain(const Device& device, MemoryAllocator& memory_allocator, const LsfgShaders& shaders_,
              VkExtent2D extent, f32 flow_scale, std::span<const LsfgImage> targets);

    LsfgChain(const LsfgChain&) = delete;
    LsfgChain& operator=(const LsfgChain&) = delete;

    void DispatchShared(vk::CommandBuffer cmdbuf, u64 frame_count);

    void DispatchGeneration(vk::CommandBuffer cmdbuf, u64 frame_count, size_t generation_count,
                            size_t generation, VkImage target);

    void Prepare(vk::CommandBuffer cmdbuf);

    [[nodiscard]] vk::ImageView& InputView(size_t index) {
        return frames.LayerView(index);
    }

    void VisitDebugImages(const DebugVisitor& visitor) const;

private:
    void CreateImages(const Device& device, MemoryAllocator& memory_allocator, VkExtent2D extent,
                      f32 flow_scale);
    void CreateConstants(MemoryAllocator& memory_allocator, f32 flow_scale);
    void CreateSamplers(const Device& device);
    void CreateSets(const Device& device, std::span<const LsfgImage> targets);

    void Bind(vk::CommandBuffer cmdbuf, size_t set, size_t slot, u64 frame_count) const;
    void Dispatch(vk::CommandBuffer cmdbuf, u32 shader, size_t iteration, VkExtent2D extent,
                  u32 tile) const;

    const LsfgShaders& shaders;

    LsfgImage frames;
    std::array<LsfgImage, LSFG_LEVELS> flow_mips;
    std::array<LsfgImage, LSFG_LEVELS> alpha_first;
    std::array<LsfgImage, LSFG_LEVELS> alpha_second;
    std::array<LsfgImage, LSFG_LEVELS> alpha_third;
    std::array<LsfgImage, LSFG_LEVELS> history;
    std::array<LsfgImage, 1> beta_first;
    std::array<LsfgImage, 1> beta_second;
    std::array<LsfgImage, LSFG_BETA_LEVELS> beta_output;
    std::array<LsfgImage, LSFG_LEVELS> gamma_first;
    std::array<LsfgImage, LSFG_LEVELS> gamma_second;
    std::array<LsfgImage, LSFG_LEVELS> motion;
    std::array<LsfgImage, LSFG_DELTA_LEVELS> delta_first;
    std::array<LsfgImage, LSFG_DELTA_LEVELS> delta_second;
    std::array<LsfgImage, LSFG_DELTA_LEVELS> delta_motion;
    std::array<LsfgImage, LSFG_DELTA_LEVELS> detail_first;
    std::array<LsfgImage, LSFG_DELTA_LEVELS> detail_second;
    std::array<LsfgImage, LSFG_DELTA_LEVELS> delta_detail;

    vk::Buffer constants;
    std::array<vk::Sampler, 3> samplers;
    vk::DescriptorPool descriptor_pool;
    vk::DescriptorSets descriptor_sets;
    bool prepared{};
};

} // namespace Vulkan
