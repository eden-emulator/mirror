// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2018 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <list>
#include <memory>

#include "video_core/host1x/gpu_device_memory_manager.h"
#include "video_core/renderer_vulkan/present/frame_gen.h"
#include "video_core/renderer_vulkan/present/layer.h"
#include "video_core/vulkan_common/vulkan_memory_allocator.h"
#include "video_core/vulkan_common/vulkan_wrapper.h"

import common.frontend;

struct PresentFilters;

namespace Tegra {
struct FramebufferConfig;
}

import common.settings;

namespace Vulkan {

class Device;
class RasterizerVulkan;
class Scheduler;
class PresentManager;
class WindowAdaptPass;

struct Frame;

struct FramebufferTextureInfo {
    VkImage image{};
    VkImageView image_view{};
    u32 width{};
    u32 height{};
    u32 scaled_width{};
    u32 scaled_height{};
};

class BlitScreen {
public:
    explicit BlitScreen(Tegra::MaxwellDeviceMemoryManager& device_memory, const Device& device,
                        MemoryAllocator& memory_allocator, PresentManager& present_manager,
                        Scheduler& scheduler, const PresentFilters& filters);
    ~BlitScreen();

    void DrawToFrame(const Device& device, RasterizerVulkan& rasterizer, Frame* frame,
                     std::span<const Tegra::FramebufferConfig> framebuffers,
                     const Layout::FramebufferLayout& layout, size_t current_swapchain_image_count,
                     VkFormat current_swapchain_view_format);

    void PrepareFrame(const Device& device, Frame* frame, const Layout::FramebufferLayout& layout);

    void SetGenerationCount(size_t count);

    [[nodiscard]] FrameGenSource GenerationSource() const;

    [[nodiscard]] bool IsGenerationFree(size_t generation) const;

    void DrawGenerated(const Device& device, Frame* frame, const Layout::FramebufferLayout& layout,
                       size_t generation, const LsfgImage& image);

    /// Draws the overlay panels on top (the screen's pass only: never in a screenshot or the
    /// applets' capture)
    void DrawOverlayPanels(bool draw) {
        overlay_panels = draw;
    }

    [[nodiscard]] vk::Framebuffer CreateFramebuffer(const Device& device, const Layout::FramebufferLayout& layout,
                                                    VkImageView image_view,
                                                    VkFormat current_view_format);

private:
    void WaitIdle(const Device& device);
    void SetWindowAdaptPass(const Device& device);
    vk::Framebuffer CreateFramebuffer(const Device& device, const VkImageView& image_view, VkExtent2D extent,
                                      VkRenderPass render_pass);

    Tegra::MaxwellDeviceMemoryManager& device_memory;
    MemoryAllocator& memory_allocator;
    PresentManager& present_manager;
    Scheduler& scheduler;
    const PresentFilters& filters;
    std::size_t image_count{};
    std::size_t image_index{};
    std::size_t generation_count{};
    VkFormat swapchain_view_format{};

    Settings::ScalingFilter scaling_filter{};
    std::unique_ptr<WindowAdaptPass> window_adapt{};
    bool overlay_panels = false;
    std::list<Layer> layers{};
};

} // namespace Vulkan
