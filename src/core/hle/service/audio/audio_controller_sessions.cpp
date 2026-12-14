// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/core.h"
#include "core/hle/service/audio/audio_controller.h"
#include "core/hle/service/audio/audio_out_manager.h"
#include "core/hle/service/sm/sm.h"

namespace Service::Audio {

void IAudioController::ApplyAudioOutVolume(float volume) {
    if (auto audout_mgr = system.ServiceManager().GetService<IAudioOutManager>("audout:u")) {
        audout_mgr->SetAllAudioOutVolume(volume);
    }
}

} // namespace Service::Audio
