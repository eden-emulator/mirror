// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2019 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

import common.types;

namespace Tegra::Engines {

struct ConstBufferInfo {
    GPUVAddr address;
    u32 size;
    bool enabled;
};

} // namespace Tegra::Engines
