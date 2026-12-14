// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#include <cstdlib>

module common;

import :controller;

namespace Common {

ControllerConsoleState& GetControllerConsoleState() {
    static ControllerConsoleState instance;
    return instance;
}

bool RunningUnderSteam() {
    static const bool launched =
        std::getenv("SteamGameId") != nullptr || std::getenv("SteamAppId") != nullptr;
    return launched;
}

} // namespace Common
