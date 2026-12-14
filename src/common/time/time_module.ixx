// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#if defined(__MINGW32__) && !defined(__clang__)
#include <chrono>
#endif

export module common.time;

export import :steady_clock;
export import :time_zone;
