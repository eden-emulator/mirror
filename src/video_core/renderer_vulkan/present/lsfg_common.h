// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

#include "video_core/vulkan_common/vulkan_memory_allocator.h"
#include "video_core/vulkan_common/vulkan_wrapper.h"

import common.types;

namespace Vulkan {

class Device;

constexpr VkFormat LSFG_DEFAULT_FORMAT = VK_FORMAT_R8G8B8A8_UNORM;
constexpr VkFormat LSFG_FLOW_FORMAT = VK_FORMAT_R8_UNORM;
constexpr VkFormat LSFG_MOTION_FORMAT = VK_FORMAT_R16G16B16A16_SFLOAT;

constexpr size_t LSFG_MAX_GENERATIONS = 3;

class LsfgImage {
public:
    LsfgImage() = default;
    LsfgImage(const Device& device, MemoryAllocator& memory_allocator, VkExtent2D extent_,
              VkFormat format_ = LSFG_DEFAULT_FORMAT, u32 layers_ = 0);

    [[nodiscard]] VkImage Handle() const {
        return *image;
    }

    [[nodiscard]] VkImageView View() const {
        return *view;
    }

    [[nodiscard]] vk::ImageView& LayerView(size_t layer) {
        return layer_views[layer];
    }

    [[nodiscard]] VkExtent2D Extent() const {
        return extent;
    }

    [[nodiscard]] VkFormat Format() const {
        return format;
    }

private:
    vk::Image image;
    vk::ImageView view;
    std::vector<vk::ImageView> layer_views;
    VkExtent2D extent{};
    VkFormat format{VK_FORMAT_UNDEFINED};
};

} // namespace Vulkan
