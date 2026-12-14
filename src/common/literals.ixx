// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2021 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

import common.types;

export module common:literals;

export namespace Common::Literals {

constexpr u64 operator""_KiB(unsigned long long int x) {
    return 1024ULL * x;
}

constexpr u64 operator""_MiB(unsigned long long int x) {
    return 1024_KiB * x;
}

constexpr u64 operator""_GiB(unsigned long long int x) {
    return 1024_MiB * x;
}

constexpr u64 operator""_TiB(unsigned long long int x) {
    return 1024_GiB * x;
}

constexpr u64 operator""_PiB(unsigned long long int x) {
    return 1024_TiB * x;
}

} // namespace Common::Literals
