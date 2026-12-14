// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: 2021 Skyline Team and Contributors
// SPDX-License-Identifier: GPL-3.0-or-later

module common.memory;

import :address_space;
import common.types;

namespace Common {

template class Common::FlatAllocator<u32, 0, 32>;

}
