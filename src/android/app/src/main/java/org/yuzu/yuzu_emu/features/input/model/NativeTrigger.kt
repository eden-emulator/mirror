// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: 2024 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

package org.yuzu.yuzu_emu.features.input.model

// Must match enum in src/common/settings/settings_input.ixx
enum class NativeTrigger(val int: Int) {
    LTrigger(0),
    RTrigger(1)
}
