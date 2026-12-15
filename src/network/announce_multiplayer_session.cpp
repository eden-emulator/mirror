// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2017 Citra Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include <thread>
#include <string>
#include <chrono>
#include <future>
#include <utility>
#include <vector>
#include <functional>

#include "common/assert.h"

module network;

import :session;
import :announce;
import :network;

import common;
import common.types;

namespace AnnounceMultiplayerRoom {
namespace {

// Discards announcements when no web backend is available.
class NullBackend final : public Backend {
public:
    void SetRoomInformation(const std::string&, const std::string&, u16, u32, u32, bool,
                            const GameInfo&) override {}
    void AddPlayer(const Member&) override {}
    WebService::WebResult Update() override {
        return {WebService::WebResult::Code::NoWebservice, "WebService is missing", ""};
    }
    WebService::WebResult Register() override {
        return {WebService::WebResult::Code::NoWebservice, "WebService is missing", ""};
    }
    void ClearPlayers() override {}
    RoomList GetRoomList() override {
        return {};
    }
    void Delete() override {}
};

} // namespace
} // namespace AnnounceMultiplayerRoom

namespace Core {

AnnounceMultiplayerSession::AnnounceMultiplayerSession(BackendFactory factory)
    : backend_factory{std::move(factory)} {
    UpdateCredentials();
}

WebService::WebResult AnnounceMultiplayerSession::Register() {
    auto room = Network::GetRoom().lock();
    if (!room) {
        return WebService::WebResult{WebService::WebResult::Code::LibError,
                                     "Network is not initialized", ""};
    }
    if (room->GetState() != Network::Room::State::Open) {
        return WebService::WebResult{WebService::WebResult::Code::LibError, "Room is not open", ""};
    }
    UpdateBackendData(room);
    WebService::WebResult result = backend->Register();
    if (result.result_code != WebService::WebResult::Code::Success) {
        return result;
    }
    LOG_INFO(WebService, "Room has been registered");
    room->SetVerifyUID(result.returned_data);
    registered = true;
    return WebService::WebResult{WebService::WebResult::Code::Success, "", ""};
}

void AnnounceMultiplayerSession::Start() {
    if (announce_multiplayer_thread.has_value()) {
        Stop();
    }
    announce_multiplayer_thread.emplace([&](std::stop_token stoken) {
        // Invokes all current bound error callbacks.
        const auto ErrorCallback = [this](WebService::WebResult result) {
            std::lock_guard lock(callback_mutex);
            for (auto callback : error_callbacks)
                (*callback)(result);
        };

        if (!registered) {
            WebService::WebResult result = Register();
            if (result.result_code != WebService::WebResult::Code::Success) {
                ErrorCallback(result);
                return;
            }
        }

        // Time between room is announced to web_service
        std::chrono::seconds const announce_timeslice(15);
        auto update_time = std::chrono::steady_clock::now();
        std::future<WebService::WebResult> future;
        while (!shutdown_event.WaitUntil(update_time)) {
            update_time = std::chrono::steady_clock::now() + announce_timeslice;
            auto room = Network::GetRoom().lock();
            if (!room) {
                break;
            }
            if (room->GetState() != Network::Room::State::Open) {
                break;
            }
            UpdateBackendData(room);
            WebService::WebResult result = backend->Update();
            if (result.result_code != WebService::WebResult::Code::Success) {
                ErrorCallback(result);
            }
            if (result.result_string == "404") {
                registered = false;
                // Needs to register the room again
                WebService::WebResult register_result = Register();
                if (register_result.result_code != WebService::WebResult::Code::Success) {
                    ErrorCallback(register_result);
                }
            }
        }
    });
}

void AnnounceMultiplayerSession::Stop() {
    if (announce_multiplayer_thread.has_value()) {
        shutdown_event.Set();
        announce_multiplayer_thread.reset();
        backend->Delete();
        registered = false;
    }
}

AnnounceMultiplayerSession::CallbackHandle AnnounceMultiplayerSession::BindErrorCallback(
    std::function<void(const WebService::WebResult&)> function) {
    std::lock_guard lock(callback_mutex);
    auto handle = std::make_shared<std::function<void(const WebService::WebResult&)>>(function);
    error_callbacks.insert(handle);
    return handle;
}

void AnnounceMultiplayerSession::UnbindErrorCallback(CallbackHandle handle) {
    std::lock_guard lock(callback_mutex);
    error_callbacks.erase(handle);
}

AnnounceMultiplayerSession::~AnnounceMultiplayerSession() {
    Stop();
}

void AnnounceMultiplayerSession::UpdateBackendData(std::shared_ptr<Network::Room> room) {
    Network::RoomInformation room_information = room->GetRoomInformation();
    std::vector<AnnounceMultiplayerRoom::Member> memberlist = room->GetRoomMemberList();
    backend->SetRoomInformation(room_information.name, room_information.description,
                                room_information.port, room_information.member_slots,
                                Network::network_version, room->HasPassword(),
                                room_information.preferred_game);
    backend->ClearPlayers();
    for (const auto& member : memberlist) {
        backend->AddPlayer(member);
    }
}

AnnounceMultiplayerRoom::RoomList AnnounceMultiplayerSession::GetRoomList() {
    return backend->GetRoomList();
}

void AnnounceMultiplayerSession::UpdateCredentials() {
    ASSERT_MSG(!IsRunning(), "Credentials can only be updated when session is not running");
    if (backend_factory) {
        backend = backend_factory();
    } else {
        backend = std::make_unique<AnnounceMultiplayerRoom::NullBackend>();
    }
}

} // namespace Core
