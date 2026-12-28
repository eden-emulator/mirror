// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <map>

#include "video_core/vulkan_common/vulkan_wrapper.h"

import common.types;

namespace Vulkan {

class Device;

class LsfgShaders {
public:
    explicit LsfgShaders(const Device& device);

    [[nodiscard]] bool IsValid() const {
        return valid;
    }

    [[nodiscard]] VkDescriptorSetLayout SetLayout() const {
        return *set_layout;
    }

    [[nodiscard]] VkPipelineLayout Layout() const {
        return *pipeline_layout;
    }

    [[nodiscard]] VkPipeline Pipeline(u32 shader_id) const {
        return *pipelines.at(shader_id);
    }

private:
    vk::DescriptorSetLayout set_layout;
    vk::PipelineLayout pipeline_layout;
    std::map<u32, vk::Pipeline> pipelines;
    bool valid{};
};

} // namespace Vulkan
