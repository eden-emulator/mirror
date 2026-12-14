// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2021 yuzu Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#include "common/common_funcs.h"

import common.types;

export module common.nvnflinger:enums;

export namespace Service::android {

enum class BufferTransformFlags : u32 {
    /// No transform flags are set
    Unset = 0x00,
    /// Flip source image horizontally (around the vertical axis)
    FlipH = 0x01,
    /// Flip source image vertically (around the horizontal axis)
    FlipV = 0x02,
    /// Rotate source image 90 degrees clockwise
    Rotate90 = 0x04,
    /// Rotate source image 180 degrees
    Rotate180 = 0x03,
    /// Rotate source image 270 degrees clockwise
    Rotate270 = 0x07,
};
DECLARE_ENUM_FLAG_OPERATORS(BufferTransformFlags);

enum class PixelFormat : u32 {
    NoFormat = 0,
    Rgba8888 = 1,
    Rgbx8888 = 2,
    Rgb888 = 3,
    Rgb565 = 4,
    Bgra8888 = 5,
    Rgba5551 = 6,
    Rgba4444 = 7,
};

} // namespace Service::android
