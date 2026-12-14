// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <utility>

#include "common/logging.h"
#include "core/core.h"
#include "core/core_host.h"
#include "core/core_timing.h"
#include "core/hle/kernel/k_event.h"
#include "core/hle/kernel/k_process.h"
#include "core/hle/kernel/k_transfer_memory.h"
#include "core/hle/kernel/kernel.h"
#include "core/memory.h"
#include "core/perf_stats.h"

// This is defined by synchapi.h and conflicts with Timing::CreateEvent
#undef CreateEvent

import common.memory;
import common.types;

namespace Core {

Memory::Memory& GetProcessMemory(Kernel::KernelCore& kernel) {
    return kernel.ApplicationProcess()->GetMemory();
}

u64 LookupProcessProgramId(Kernel::KernelCore& kernel, u64 process_id) {
    auto process = kernel.GetProcessByProcessId(process_id);
    return process.IsNull() ? 0 : process->GetProgramId();
}

u64 System::GetApplicationProcessProgramID() const {
    const auto* const process = ApplicationProcess();
    return process != nullptr ? process->GetProgramId() : 0;
}

u64 System::ResolveCallerProgramId(u64 process_id) const {
    if (const auto program_id = GetProgramIdForProcessId(process_id); program_id != 0) {
        return program_id;
    }

    const auto fallback = GetApplicationProcessProgramID();
    LOG_WARNING(Core,
                "Could not resolve caller process_id={}, falling back to application {:016X}",
                process_id, fallback);
    return fallback;
}

Memory::GuestMemoryAccess& System::ApplicationGuestMemory() {
    return ApplicationMemory();
}

std::chrono::nanoseconds System::GlobalTimeNs() {
    return CoreTiming().GetGlobalTimeNs();
}

std::chrono::microseconds System::GlobalTimeUs() {
    return CoreTiming().GetGlobalTimeUs();
}

std::shared_ptr<Timing::EventType> System::CreateTimingEvent(std::string name,
                                                           TimedCallback&& callback) {
    return Timing::CreateEvent(std::move(name), std::move(callback));
}

void System::ScheduleLoopingEvent(std::chrono::nanoseconds start_time,
                                  std::chrono::nanoseconds resched_time,
                                  const std::shared_ptr<Timing::EventType>& event) {
    CoreTiming().ScheduleLoopingEvent(start_time, resched_time, event);
}

void System::UnscheduleEvent(const std::shared_ptr<Timing::EventType>& event) {
    CoreTiming().UnscheduleEvent(event, {});
}

void System::SignalEvent(Kernel::KEvent& event) {
    event.Signal(Kernel());
}

void System::ClearEvent(Kernel::KEvent& event) {
    event.Clear(Kernel());
}

void System::OpenProcess(Kernel::KProcess& process) {
    process.Open(Kernel());
}

void System::CloseProcess(Kernel::KProcess& process) {
    process.Close(Kernel());
}

Memory::GuestMemoryAccess& System::ProcessMemory(Kernel::KProcess& process) {
    return process.GetMemory();
}

Common::ProcessAddress System::TransferMemoryAddress(Kernel::KTransferMemory& transfer_memory) {
    return transfer_memory.GetSourceAddress();
}

u64 System::GPUTicks() {
    return CoreTiming().GetGPUTicks();
}

void System::EndGameFrame() {
    GetPerfStats().EndGameFrame();
}

} // namespace Core
