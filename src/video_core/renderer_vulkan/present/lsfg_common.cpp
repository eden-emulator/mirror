// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>

#include "video_core/renderer_vulkan/present/lsfg_common.h"
#include "video_core/vulkan_common/vulkan_device.h"

namespace Vulkan {

namespace {

[[nodiscard]] vk::ImageView CreateLayerView(const Device& device, VkImage image, VkFormat format,
                                            VkImageViewType type, u32 base_layer, u32 layers) {
    return device.GetLogical().CreateImageView(VkImageViewCreateInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .image = image,
        .viewType = type,
        .format = format,
        .components{},
        .subresourceRange{
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = base_layer,
            .layerCount = layers,
        },
    });
}

} // Anonymous namespace

LsfgImage::LsfgImage(const Device& device, MemoryAllocator& memory_allocator, VkExtent2D extent_,
                     VkFormat format_, u32 layers_)
    : extent{std::max(1u, extent_.width), std::max(1u, extent_.height)}, format{format_} {
    const bool arrayed = layers_ != 0;
    const u32 layers = std::max(1u, layers_);
    image = memory_allocator.CreateImage(VkImageCreateInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format,
        .extent = {.width = extent.width, .height = extent.height, .depth = 1},
        .mipLevels = 1,
        .arrayLayers = layers,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
                 VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    });
    view = CreateLayerView(device, *image, format,
                           arrayed ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, 0,
                           layers);
    for (u32 layer = 0; layer < layers; ++layer) {
        layer_views.push_back(
            CreateLayerView(device, *image, format, VK_IMAGE_VIEW_TYPE_2D, layer, 1));
    }
}

} // namespace Vulkan
