// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

// GCC needs these for some reason
// maybe https://gcc.gnu.org/bugzilla/show_bug.cgi?id=126577
#include <memory>
#include <string>
#include <thread>

export module web_service;

export import :backend;
export import :announce;
