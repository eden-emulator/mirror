// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#include <array>
#include <cstddef>

module common;

import :overlay;

namespace Common {

std::array<OverlayPanel, OverlayPanelCount>& GetOverlayPanels() {
    static std::array<OverlayPanel, OverlayPanelCount> panels;
    static const bool placed = [] {
        panels[static_cast<std::size_t>(OverlayPanelId::Hints)].anchor = OverlayAnchor::BottomLeft;
        panels[static_cast<std::size_t>(OverlayPanelId::Cheats)].anchor = OverlayAnchor::TopRight;
        return true;
    }();
    (void)placed;
    return panels;
}

} // namespace Common
