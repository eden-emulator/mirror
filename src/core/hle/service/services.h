// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2024 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include <stop_token>

namespace Core {
class System;
}

namespace Kernel {
class KernelCore;
}

namespace Service {

namespace SM {
class ServiceManager;
}

/// @brief The purpose of this class is to own any objects that need to be shared across the other service
/// implementations. Will be torn down when the global system instance is shutdown.
class Services final {
public:
    static std::shared_ptr<SM::ServiceManager> CreateManager(Kernel::KernelCore& kernel);

    explicit Services(std::shared_ptr<SM::ServiceManager>& sm, Core::System& system,
                      std::stop_token token);
    ~Services() = default;
};

} // namespace Service
