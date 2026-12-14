// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

/* This file is part of the dynarmic project.
 * Copyright (c) 2020 MerryMage
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

import common.types;

namespace Dynarmic {
namespace A32 {

enum class ArchVersion : u8 {
    v3,
    v4,
    v4T,
    v5TE,
    v6K,
    v6T2,
    v7,
    v8,
};

}  // namespace A32
}  // namespace Dynarmic
