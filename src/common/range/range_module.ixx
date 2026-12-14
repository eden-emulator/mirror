// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#if defined(__MINGW32__) && !defined(__clang__)
#include <mutex>
#endif

export module common.range;

export import :range_map;
export import :range_mutex;
export import :range_sets;
