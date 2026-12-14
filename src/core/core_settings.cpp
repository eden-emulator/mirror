// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <chrono>
#include <cstring>
#include <memory>

#include "core/core.h"
#include "core/hle/service/glue/time/static.h"
#include "core/hle/service/glue/time/time_zone.h"
#include "core/hle/service/psc/time/static.h"
#include "core/hle/service/psc/time/system_clock.h"
#include "core/hle/service/set/system_settings_server.h"
#include "core/hle/service/sm/sm.h"
#include "video_core/renderer_base.h"

import common.settings;
import common.types;

namespace Core {
namespace {

void RefreshTime(System& system) {
    if (!system.IsPoweredOn()) {
        return;
    }

    auto settings_service =
        system.ServiceManager().GetService<Service::Set::ISystemSettingsServer>("set:sys", true);
    auto static_service_a =
        system.ServiceManager().GetService<Service::Glue::Time::StaticService>("time:a", true);

    auto static_service_s =
        system.ServiceManager().GetService<Service::PSC::Time::StaticService>("time:s", true);

    std::shared_ptr<Service::PSC::Time::SystemClock> user_clock;
    static_service_a->GetStandardUserSystemClock(&user_clock);

    std::shared_ptr<Service::PSC::Time::SystemClock> local_clock;
    static_service_a->GetStandardLocalSystemClock(&local_clock);

    std::shared_ptr<Service::PSC::Time::SystemClock> network_clock;
    static_service_s->GetStandardNetworkSystemClock(&network_clock);

    std::shared_ptr<Service::Glue::Time::TimeZoneService> timezone_service;
    static_service_a->GetTimeZoneService(&timezone_service);

    Service::PSC::Time::LocationName name{};
    auto new_name = Settings::GetTimeZoneString(Settings::values.time_zone_index.GetValue());
    std::memcpy(name.data(), new_name.data(), (std::min)(name.size(), new_name.size()));

    timezone_service->SetDeviceLocationName(name);

    u64 time_offset = 0;
    if (Settings::values.custom_rtc_enabled) {
        time_offset = Settings::values.custom_rtc_offset.GetValue();
    }

    const auto posix_time = std::chrono::system_clock::now().time_since_epoch();
    const u64 current_time =
        +std::chrono::duration_cast<std::chrono::seconds>(posix_time).count();
    const u64 new_time = current_time + time_offset;

    Service::PSC::Time::SystemClockContext context{};
    settings_service->SetUserSystemClockContext(context);
    user_clock->SetCurrentTime(new_time);

    local_clock->SetCurrentTime(new_time);

    network_clock->GetSystemClockContext(&context);
    settings_service->SetNetworkSystemClockContext(context);
    network_clock->SetCurrentTime(new_time);
}

} // namespace

void System::ApplySettings() {
    RefreshTime(*this);

    if (IsPoweredOn()) {
        Renderer().RefreshBaseSettings();
    }
}

} // namespace Core
