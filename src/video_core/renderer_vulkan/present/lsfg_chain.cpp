// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <cstring>
#include <deque>
#include <vector>

#include "video_core/frame_gen/lossless_dll.h"
#include "video_core/renderer_vulkan/present/lsfg_chain.h"
#include "video_core/renderer_vulkan/present/lsfg_shaders.h"
#include "video_core/renderer_vulkan/present/util.h"
#include "video_core/vulkan_common/vulkan_device.h"

namespace Vulkan {

namespace {

namespace Shader = VideoCore::FrameGen::PerformanceShader;

constexpr u32 MIPMAP_TILE = 64;
constexpr u32 NETWORK_TILE = 8;
constexpr u32 BETA_OUTPUT_TILE = 32;
constexpr u32 GENERATE_TILE = 16;

constexpr size_t FIRST_DELTA_LEVEL = LSFG_LEVELS - LSFG_DELTA_LEVELS;
constexpr size_t GENERATION_WAVES = LSFG_LEVELS * Shader::GAMMA.size();
constexpr size_t GENERATION_SLOTS = LSFG_MAX_GENERATIONS * (LSFG_MAX_GENERATIONS + 1) / 2;

constexpr VkDeviceSize CONSTANTS_STRIDE = 256;

struct LsfgConstants {
    f32 timestamp;
    u32 source_index;
    u32 advanced_color_kind;
    u32 hdr_support;
    f32 resolution_inv_scale;
    f32 ui_threshold;
};
static_assert(sizeof(LsfgConstants) == 24);

[[nodiscard]] constexpr size_t GenerationSlot(size_t generation_count, size_t generation) {
    return (generation_count - 1) * generation_count / 2 + generation;
}

[[nodiscard]] constexpr VkDeviceSize ConstantsOffset(size_t slot, u64 frame_count) {
    return (slot * LSFG_SOURCE_PERIOD + frame_count % LSFG_SOURCE_PERIOD) * CONSTANTS_STRIDE;
}

[[nodiscard]] constexpr VkExtent2D Halve(VkExtent2D extent) {
    return VkExtent2D{.width = (extent.width + 1) >> 1, .height = (extent.height + 1) >> 1};
}

[[nodiscard]] constexpr VkExtent2D Shift(VkExtent2D extent, size_t shift) {
    return VkExtent2D{.width = extent.width >> shift, .height = extent.height >> shift};
}

[[nodiscard]] constexpr u32 GroupCount(u32 size, u32 tile) {
    return (size + tile - 1) / tile;
}

void ComputeBarrier(vk::CommandBuffer cmdbuf) {
    static constexpr VkMemoryBarrier barrier{
        .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
        .pNext = nullptr,
        .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT,
    };
    cmdbuf.PipelineBarrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                           VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, barrier);
}

[[nodiscard]] VkImageMemoryBarrier ImageBarrier(VkImage image, VkAccessFlags src_access,
                                                VkAccessFlags dst_access,
                                                VkImageLayout old_layout) {
    return VkImageMemoryBarrier{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .pNext = nullptr,
        .srcAccessMask = src_access,
        .dstAccessMask = dst_access,
        .oldLayout = old_layout,
        .newLayout = VK_IMAGE_LAYOUT_GENERAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image,
        .subresourceRange{
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = VK_REMAINING_ARRAY_LAYERS,
        },
    };
}

class SetWriter {
public:
    explicit SetWriter(VkDescriptorSet set_) : set{set_} {}

    void Constants(VkBuffer buffer) {
        buffer_info = VkDescriptorBufferInfo{
            .buffer = buffer,
            .offset = 0,
            .range = sizeof(LsfgConstants),
        };
        Push(1).pBufferInfo = &buffer_info;
    }

    void Sampler(VkSampler sampler) {
        auto& infos = image_infos.emplace_back();
        infos.push_back(VkDescriptorImageInfo{
            .sampler = sampler,
            .imageView = VK_NULL_HANDLE,
            .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        });
        Push(1).pImageInfo = infos.data();
    }

    void Images(std::span<const LsfgImage> images) {
        auto& infos = image_infos.emplace_back();
        for (const LsfgImage& image : images) {
            infos.push_back(VkDescriptorImageInfo{
                .sampler = VK_NULL_HANDLE,
                .imageView = image.View(),
                .imageLayout = VK_IMAGE_LAYOUT_GENERAL,
            });
        }
        Push(static_cast<u32>(infos.size())).pImageInfo = infos.data();
    }

    void Commit(const Device& device) {
        device.GetLogical().UpdateDescriptorSets(writes, {});
    }

private:
    VkWriteDescriptorSet& Push(u32 count) {
        const u32 binding = static_cast<u32>(writes.size());
        return writes.emplace_back(VkWriteDescriptorSet{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .pNext = nullptr,
            .dstSet = set,
            .dstBinding = binding,
            .dstArrayElement = 0,
            .descriptorCount = count,
            .descriptorType = LSFG_BINDINGS[binding].type,
            .pImageInfo = nullptr,
            .pBufferInfo = nullptr,
            .pTexelBufferView = nullptr,
        });
    }

    VkDescriptorSet set;
    VkDescriptorBufferInfo buffer_info{};
    std::deque<std::vector<VkDescriptorImageInfo>> image_infos;
    std::vector<VkWriteDescriptorSet> writes;
};

} // Anonymous namespace

LsfgChain::LsfgChain(const Device& device, MemoryAllocator& memory_allocator,
                     const LsfgShaders& shaders_, VkExtent2D extent, f32 flow_scale,
                     std::span<const LsfgImage> targets)
    : shaders{shaders_} {
    CreateImages(device, memory_allocator, extent, flow_scale);
    CreateConstants(memory_allocator, flow_scale);
    CreateSamplers(device);
    CreateSets(device, targets);
}

void LsfgChain::CreateImages(const Device& device, MemoryAllocator& memory_allocator,
                             VkExtent2D extent, f32 flow_scale) {
    const auto make = [&](VkExtent2D size, VkFormat format, u32 layers) {
        return LsfgImage(device, memory_allocator, size, format, layers);
    };
    const VkExtent2D flow_extent{
        .width = std::max(1u, static_cast<u32>(static_cast<f32>(extent.width) * flow_scale)),
        .height = std::max(1u, static_cast<u32>(static_cast<f32>(extent.height) * flow_scale)),
    };

    frames = make(extent, LSFG_DEFAULT_FORMAT, LSFG_FRAMES);
    for (size_t i = 0; i < LSFG_LEVELS; ++i) {
        flow_mips[i] = make(Shift(flow_extent, i), LSFG_FLOW_FORMAT, 0);
    }
    for (size_t i = 0; i < LSFG_LEVELS; ++i) {
        const VkExtent2D half = Halve(flow_mips[LSFG_LEVELS - 1 - i].Extent());
        const VkExtent2D quarter = Halve(half);
        alpha_first[i] = make(half, LSFG_DEFAULT_FORMAT, 1);
        alpha_second[i] = make(half, LSFG_DEFAULT_FORMAT, 1);
        alpha_third[i] = make(quarter, LSFG_DEFAULT_FORMAT, 2);
        history[i] = make(quarter, LSFG_DEFAULT_FORMAT, 2 * LSFG_HISTORY);
        gamma_first[i] = make(quarter, LSFG_DEFAULT_FORMAT, 3);
        gamma_second[i] = make(quarter, LSFG_DEFAULT_FORMAT, 2);
        motion[i] = make(quarter, LSFG_MOTION_FORMAT, 0);
    }

    const VkExtent2D beta_extent = history[LSFG_LEVELS - 1].Extent();
    beta_first[0] = make(beta_extent, LSFG_DEFAULT_FORMAT, 2);
    beta_second[0] = make(beta_extent, LSFG_DEFAULT_FORMAT, 2);
    for (size_t i = 0; i < LSFG_BETA_LEVELS; ++i) {
        beta_output[i] = make(Shift(beta_extent, i), LSFG_FLOW_FORMAT, 0);
    }
    for (size_t i = 0; i < LSFG_DELTA_LEVELS; ++i) {
        const VkExtent2D size = history[FIRST_DELTA_LEVEL + i].Extent();
        delta_first[i] = make(size, LSFG_DEFAULT_FORMAT, 3);
        delta_second[i] = make(size, LSFG_DEFAULT_FORMAT, 2);
        delta_motion[i] = make(size, LSFG_MOTION_FORMAT, 0);
        detail_first[i] = make(size, LSFG_DEFAULT_FORMAT, 1);
        detail_second[i] = make(size, LSFG_DEFAULT_FORMAT, 1);
        delta_detail[i] = make(size, LSFG_MOTION_FORMAT, 0);
    }
}

void LsfgChain::CreateConstants(MemoryAllocator& memory_allocator, f32 flow_scale) {
    constants = memory_allocator.CreateBuffer(
        VkBufferCreateInfo{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .size = ConstantsOffset(GENERATION_SLOTS, 0),
            .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0,
            .pQueueFamilyIndices = nullptr,
        },
        MemoryUsage::Upload);

    const std::span<u8> mapped = constants.Mapped();
    for (size_t count = 1; count <= LSFG_MAX_GENERATIONS; ++count) {
        for (size_t generation = 0; generation < count; ++generation) {
            for (u32 source = 0; source < LSFG_SOURCE_PERIOD; ++source) {
                const LsfgConstants values{
                    .timestamp = static_cast<f32>(generation + 1) / static_cast<f32>(count + 1),
                    .source_index = source,
                    .advanced_color_kind = 0,
                    .hdr_support = 0,
                    .resolution_inv_scale = 1.0f / flow_scale,
                    .ui_threshold = 0.5f,
                };
                const size_t offset = ConstantsOffset(GenerationSlot(count, generation), source);
                std::memcpy(mapped.data() + offset, &values, sizeof(values));
            }
        }
    }
    constants.Flush();
}

void LsfgChain::CreateSamplers(const Device& device) {
    const auto make = [&](VkSamplerAddressMode address_mode, VkBorderColor border_color) {
        return device.GetLogical().CreateSampler(VkSamplerCreateInfo{
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .magFilter = VK_FILTER_LINEAR,
            .minFilter = VK_FILTER_LINEAR,
            .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
            .addressModeU = address_mode,
            .addressModeV = address_mode,
            .addressModeW = address_mode,
            .mipLodBias = 0.0f,
            .anisotropyEnable = VK_FALSE,
            .maxAnisotropy = 0.0f,
            .compareEnable = VK_FALSE,
            .compareOp = VK_COMPARE_OP_NEVER,
            .minLod = 0.0f,
            .maxLod = VK_LOD_CLAMP_NONE,
            .borderColor = border_color,
            .unnormalizedCoordinates = VK_FALSE,
        });
    };
    samplers[0] = make(VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
                       VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK);
    samplers[1] = make(VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
                       VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE);
    samplers[2] = make(VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                       VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK);
}

void LsfgChain::CreateSets(const Device& device, std::span<const LsfgImage> targets) {
    u32 descriptors = 0;
    for (const LsfgBinding& binding : LSFG_BINDINGS) {
        descriptors += binding.count;
    }
    descriptor_pool = CreateWrappedDescriptorPool(
        device, descriptors * targets.size(), targets.size(),
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_DESCRIPTOR_TYPE_SAMPLER,
         VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE});
    const std::vector<VkDescriptorSetLayout> layouts(targets.size(), shaders.SetLayout());
    descriptor_sets = CreateWrappedDescriptorSets(descriptor_pool, layouts);

    for (size_t i = 0; i < targets.size(); ++i) {
        SetWriter writer{descriptor_sets[i]};
        writer.Constants(*constants);
        for (const vk::Sampler& sampler : samplers) {
            writer.Sampler(*sampler);
        }
        writer.Images(std::span{&frames, 1});
        writer.Images(flow_mips);
        writer.Images(flow_mips);
        writer.Images(alpha_first);
        writer.Images(alpha_first);
        writer.Images(alpha_second);
        writer.Images(alpha_second);
        writer.Images(alpha_third);
        writer.Images(alpha_third);
        writer.Images(history);
        writer.Images(history);
        writer.Images(beta_first);
        writer.Images(beta_first);
        writer.Images(beta_second);
        writer.Images(beta_second);
        writer.Images(beta_first);
        writer.Images(beta_first);
        writer.Images(beta_second);
        writer.Images(beta_second);
        writer.Images(beta_output);
        writer.Images(beta_output);
        writer.Images(gamma_first);
        writer.Images(gamma_first);
        writer.Images(gamma_second);
        writer.Images(gamma_second);
        writer.Images(gamma_first);
        writer.Images(gamma_first);
        writer.Images(gamma_second);
        writer.Images(gamma_second);
        writer.Images(motion);
        writer.Images(motion);
        writer.Images(delta_first);
        writer.Images(delta_first);
        writer.Images(delta_second);
        writer.Images(delta_second);
        writer.Images(delta_first);
        writer.Images(delta_first);
        writer.Images(delta_second);
        writer.Images(delta_second);
        writer.Images(delta_motion);
        writer.Images(delta_motion);
        writer.Images(detail_first);
        writer.Images(detail_first);
        writer.Images(detail_second);
        writer.Images(detail_second);
        writer.Images(detail_first);
        writer.Images(detail_first);
        writer.Images(detail_second);
        writer.Images(detail_second);
        writer.Images(delta_detail);
        writer.Images(delta_detail);
        writer.Images(targets.subspan(i, 1));
        writer.Commit(device);
    }
}

void LsfgChain::Prepare(vk::CommandBuffer cmdbuf) {
    if (prepared) {
        return;
    }
    prepared = true;

    std::vector<VkImageMemoryBarrier> barriers;
    const auto add = [&barriers](std::span<const LsfgImage> images) {
        for (const LsfgImage& image : images) {
            barriers.push_back(ImageBarrier(
                image.Handle(), 0, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT,
                VK_IMAGE_LAYOUT_UNDEFINED));
        }
    };
    add(std::span{&frames, 1});
    add(flow_mips);
    add(alpha_first);
    add(alpha_second);
    add(alpha_third);
    add(history);
    add(beta_first);
    add(beta_second);
    add(beta_output);
    add(gamma_first);
    add(gamma_second);
    add(motion);
    add(delta_first);
    add(delta_second);
    add(delta_motion);
    add(detail_first);
    add(detail_second);
    add(delta_detail);
    cmdbuf.PipelineBarrier(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                           0, {}, {}, barriers);
}

void LsfgChain::Bind(vk::CommandBuffer cmdbuf, size_t set, size_t slot, u64 frame_count) const {
    const u32 offset = static_cast<u32>(ConstantsOffset(slot, frame_count));
    cmdbuf.BindDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, shaders.Layout(), 0,
                              descriptor_sets[set], offset);
}

void LsfgChain::Dispatch(vk::CommandBuffer cmdbuf, u32 shader, size_t iteration,
                         VkExtent2D extent, u32 tile) const {
    cmdbuf.BindPipeline(VK_PIPELINE_BIND_POINT_COMPUTE, shaders.Pipeline(shader));
    cmdbuf.PushConstants(shaders.Layout(), VK_SHADER_STAGE_COMPUTE_BIT,
                         LsfgPushConstants{
                             .first_iteration = iteration == 0 ? 1u : 0u,
                             .iteration = static_cast<u32>(iteration),
                         });
    cmdbuf.Dispatch(GroupCount(extent.width, tile), GroupCount(extent.height, tile), 1);
}

void LsfgChain::DispatchShared(vk::CommandBuffer cmdbuf, u64 frame_count) {
    Bind(cmdbuf, 0, 0, frame_count);
    ComputeBarrier(cmdbuf);
    Dispatch(cmdbuf, Shader::MIPMAPS, 0, flow_mips[0].Extent(), MIPMAP_TILE);

    for (size_t stage = 0; stage < Shader::ALPHA.size(); ++stage) {
        ComputeBarrier(cmdbuf);
        const auto& outputs = stage < 2 ? alpha_first : history;
        for (size_t i = 0; i < LSFG_LEVELS; ++i) {
            Dispatch(cmdbuf, Shader::ALPHA[stage], i, outputs[i].Extent(), NETWORK_TILE);
        }
    }

    for (size_t stage = 0; stage < Shader::BETA.size(); ++stage) {
        ComputeBarrier(cmdbuf);
        const bool last = stage + 1 == Shader::BETA.size();
        Dispatch(cmdbuf, Shader::BETA[stage], 0, beta_first[0].Extent(),
                 last ? BETA_OUTPUT_TILE : NETWORK_TILE);
    }
}

void LsfgChain::DispatchGeneration(vk::CommandBuffer cmdbuf, u64 frame_count,
                                   size_t generation_count, size_t generation, VkImage target) {
    Bind(cmdbuf, generation, GenerationSlot(generation_count, generation), frame_count);

    for (size_t wave = 0; wave < GENERATION_WAVES; ++wave) {
        const size_t level = wave / Shader::GAMMA.size();
        const size_t stage = wave % Shader::GAMMA.size();
        const VkExtent2D extent = history[level].Extent();

        ComputeBarrier(cmdbuf);
        Dispatch(cmdbuf, Shader::GAMMA[stage], level, extent, NETWORK_TILE);
        if (level >= FIRST_DELTA_LEVEL) {
            const size_t delta = level - FIRST_DELTA_LEVEL;
            Dispatch(cmdbuf, Shader::DELTA_MOTION[stage], delta, extent, NETWORK_TILE);
            Dispatch(cmdbuf, Shader::DELTA_DETAIL[stage], delta, extent, NETWORK_TILE);
        }
    }

    ComputeBarrier(cmdbuf);
    cmdbuf.PipelineBarrier(VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                           VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0,
                           ImageBarrier(target, 0, VK_ACCESS_SHADER_WRITE_BIT,
                                        VK_IMAGE_LAYOUT_UNDEFINED));
    Dispatch(cmdbuf, Shader::GENERATE, 0, frames.Extent(), GENERATE_TILE);
    cmdbuf.PipelineBarrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                           VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0,
                           ImageBarrier(target, VK_ACCESS_SHADER_WRITE_BIT,
                                        VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL));
}

void LsfgChain::VisitDebugImages(const DebugVisitor& visitor) const {
    const auto visit = [&visitor](const std::string& name, std::span<const LsfgImage> images) {
        for (size_t i = 0; i < images.size(); ++i) {
            visitor(name + std::to_string(i), images[i]);
        }
    };
    visit("in", std::span{&frames, 1});
    visit("flow_mip", flow_mips);
    visit("alpha", history);
    visit("beta", beta_output);
    visit("motion", motion);
    visit("delta_motion", delta_motion);
    visit("delta_detail", delta_detail);
}

} // namespace Vulkan
