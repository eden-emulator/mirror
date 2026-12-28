// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2025 lsfg-vk
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <vector>

import common.types;

namespace VideoCore::FrameGen {

enum class LosslessStatus : u32 {
    Ok,
    NotInstalled,
    UnreadableFile,
    NotPortableExecutable,
    MissingShaders,
};

using ShaderModules = std::map<u32, std::vector<u32>>;

namespace PerformanceShader {
constexpr u32 MIPMAPS = 0;
constexpr u32 GENERATE = 1;
constexpr std::array<u32, 5> GAMMA{75, 76, 77, 78, 79};
constexpr std::array<u32, 5> DELTA_MOTION{80, 81, 82, 83, 84};
constexpr std::array<u32, 4> ALPHA{85, 86, 87, 88};
constexpr std::array<u32, 5> DELTA_DETAIL{89, 90, 91, 92, 93};
constexpr std::array<u32, 5> BETA{94, 95, 96, 97, 98};
} // namespace PerformanceShader

[[nodiscard]] std::filesystem::path GetLosslessDllPath();

[[nodiscard]] LosslessStatus ValidateLosslessDll(const std::filesystem::path& path);

[[nodiscard]] LosslessStatus GetInstalledLosslessStatus();

[[nodiscard]] LosslessStatus LoadShaderModules(ShaderModules& out_modules);

bool RemoveInstalledLosslessDll();

} // namespace VideoCore::FrameGen
