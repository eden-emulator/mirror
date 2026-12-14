// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2020 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include <string>

export module common:demangle;

export namespace Common {

std::string DemangleSymbol(const std::string& mangled);

} // namespace Common
