// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#include <cmath>

module common;

import :vector;

namespace Common::Detail {

float VectorLengthSqrt(float squared_length) {
    return std::sqrt(squared_length);
}

} // namespace Common::Detail
