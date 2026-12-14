// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2018 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "core/file_sys/vfs/vfs_types.h"

import common.types;

namespace FileSys::SystemArchive {

VirtualFile SynthesizeSystemArchive(u64 title_id);

} // namespace FileSys::SystemArchive
