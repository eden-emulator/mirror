// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include "audio_core/audio_core.h"
#include "common/logging.h"
#include "core/core.h"
#include "core/hle/service/audio/audio_controller.h"

namespace Service::Audio {

void IAudioController::ApplyOutputVolume(float volume, std::string_view failure_message) {
    try {
        auto& sink = system.AudioCore().GetOutputSink();
        sink.SetSystemVolume(volume);
        sink.SetDeviceVolume(volume);
    } catch (...) {
        LOG_WARNING(Audio, "{}", failure_message);
    }

    ApplyAudioOutVolume(volume);
}

} // namespace Service::Audio
