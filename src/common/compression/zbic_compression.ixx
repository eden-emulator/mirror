// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#include <span>

export module common.zbic;

import common.types;

export namespace Common::Compression {

[[nodiscard]] bool IsZBIC(std::span<const u8> src);

[[nodiscard]] int DecompressDataZBIC(std::span<u8> dst, std::span<const u8> src);

} // namespace Common::Compression
