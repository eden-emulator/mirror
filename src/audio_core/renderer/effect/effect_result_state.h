// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2022 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

import common.types;

namespace AudioCore::Renderer {

struct EffectResultState {
    std::array<u8, 0x80> state;
};

} // namespace AudioCore::Renderer
