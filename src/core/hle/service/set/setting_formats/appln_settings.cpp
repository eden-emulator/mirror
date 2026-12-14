// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2018 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "core/hle/service/set/setting_formats/appln_settings.h"

import common.uuid;

namespace Service::Set {

ApplnSettings DefaultApplnSettings() {
    ApplnSettings settings{};

    settings.mii_author_id = Common::UUID::MakeDefault();

    return settings;
}

} // namespace Service::Set
