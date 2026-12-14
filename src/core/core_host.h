// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

import common.types;

namespace Kernel {
class KernelCore;
}

namespace Core {

namespace Memory {
class Memory;
}

Memory::Memory& GetProcessMemory(Kernel::KernelCore& kernel);
u64 LookupProcessProgramId(Kernel::KernelCore& kernel, u64 process_id);

} // namespace Core
