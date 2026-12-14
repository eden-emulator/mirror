// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

export module common:device_power_state;

export namespace Common {
struct PowerStatus {
    int percentage = -1;
    bool charging = false;
    bool has_battery = true;
};

PowerStatus GetPowerStatus();
} // namespace Common