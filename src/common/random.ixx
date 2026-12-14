// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#include <random>

export module common:random;

import common.types;

export namespace Common::Random {
    [[nodiscard]] u32 Random32(u32 seed) noexcept;
    [[nodiscard]] u64 Random64(u64 seed) noexcept;
    [[nodiscard]] std::mt19937 GetMT19937() noexcept;
}
