// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2024 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "core/hle/service/cmif_types.h"
#include "core/hle/service/ns/async_result.h"
#include "core/hle/service/ns/language.h"
#include "core/hle/service/ns/ns_types.h"
#include "core/hle/service/os/event.h"
#include "core/hle/service/service.h"

import common.uuid;

namespace Service::NS {

class IApplicationManagerInterface final : public ServiceFramework<IApplicationManagerInterface> {
public:
    explicit IApplicationManagerInterface(Core::System& system_);
    ~IApplicationManagerInterface() override;

    Result UnregisterNetworkServiceAccountWithUserSaveDataDeletion(Common::UUID user_id);
    Result GetApplicationControlData(OutBuffer<BufferAttr_HipcMapAlias> out_buffer,
                                     Out<u32> out_actual_size,
                                     ApplicationControlSource application_control_source,
                                     u64 application_id);
    Result GetApplicationDesiredLanguage(Out<ApplicationLanguage> out_desired_language,
                                         u32 supported_languages);
    Result ConvertApplicationLanguageToLanguageCode(Out<u64> out_language_code,
                                                    ApplicationLanguage application_language);
    Result ListApplicationRecord(OutArray<ApplicationRecord, BufferAttr_HipcMapAlias> out_records,
                                 Out<s32> out_count, s32 offset);
    Result GetApplicationRecordUpdateSystemEvent(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result GetGameCardMountFailureEvent(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result GetGameCardWakenReadyEvent(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result IsGameCardApplicationRunning(Out<bool> out_is_running);
    Result Unknown936(Out<u64> out_result);
    Result IsAnyApplicationEntityInstalled(Out<bool> out_is_any_application_entity_installed);
    Result GetApplicationViewDeprecated(
        OutArray<ApplicationViewV19, BufferAttr_HipcMapAlias> out_application_views,
        InArray<u64, BufferAttr_HipcMapAlias> application_ids);
    Result GetApplicationViewWithPromotionInfo(
        OutBuffer<BufferAttr_HipcMapAlias> out_buffer,
        Out<u32> out_count,
        InArray<u64, BufferAttr_HipcMapAlias> application_ids);
    Result GetApplicationView(
        OutArray<ApplicationViewV20, BufferAttr_HipcMapAlias> out_application_views,
        InArray<u64, BufferAttr_HipcMapAlias> application_ids);
    Result GetApplicationRightsOnClient(
        OutArray<ApplicationRightsOnClient, BufferAttr_HipcMapAlias> out_rights, Out<u32> out_count,
        u32 flags, u64 application_id, Uid account_id);
    Result CheckSdCardMountStatus();
    Result GetSdCardMountStatusChangedEvent(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result GetTotalSpaceSize(Out<s64> out_total_space_size, FileSys::StorageId storage_id);
    Result GetFreeSpaceSize(Out<s64> out_free_space_size, FileSys::StorageId storage_id);
    Result GetGameCardUpdateDetectionEvent(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result ResumeAll();
    Result IsQualificationTransitionSupportedByProcessId(Out<bool> out_is_supported,
                                                         u64 process_id);
    Result DeleteApplicationEntity(u64 application_id);
    Result DeleteApplicationCompletely(u64 application_id);
    Result GetStorageSize(Out<s64> out_total_space_size, Out<s64> out_free_space_size,
                          FileSys::StorageId storage_id);
    Result TouchApplication(u64 application_id);
    Result IsApplicationUpdateRequested(Out<bool> out_update_required, Out<u32> out_update_version,
                                        u64 application_id);
    Result CheckApplicationLaunchVersion(u64 application_id);
    Result GetApplicationTerminateResult(Out<Result> out_result, u64 application_id);
    Result GetApplicationLogoData(Out<s64> out_size,
                                  OutBuffer<BufferAttr_HipcMapAlias> out_buffer,
                                  u64 application_id,
                                  InBuffer<BufferAttr_HipcMapAlias> logo_path_buffer);
    Result Unknown3250(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result Unknown3251(Out<s64> out_count, OutBuffer<BufferAttr_HipcMapAlias> out_buffer);
    Result Unknown3253(Out<s64> out_count, OutBuffer<BufferAttr_HipcMapAlias> out_buffer,
                       u64 arg);
    Result Unknown3254(Out<s64> out_count, OutBuffer<BufferAttr_HipcMapAlias> out_buffer);
    Result Unknown3255(u8 arg, u64 id);
    Result Unknown3256(std::array<u8, 0x48> args);
    Result Unknown3257(u64 id);
    Result Unknown3258(Out<s64> out_count, OutBuffer<BufferAttr_HipcMapAlias> out_buffer,
                       u64 arg);
    Result Unknown3259(bool flag, u64 id);
    Result Unknown3260(bool flag1, bool flag2, u64 arg1, u64 arg2);
    Result Unknown3261(Out<bool> out_result, u64 arg);
    Result Unknown3262(Out<s64> out_count, OutBuffer<BufferAttr_HipcMapAlias> out_buffer);
    Result Unknown4022(OutCopyHandle<Kernel::KReadableEvent> out_event);
    Result Unknown4023(Out<u64> out_result);
    Result Unknown4042(OutInterface<IAsyncResult> out_interface,
                       OutCopyHandle<Kernel::KReadableEvent> out_event,
                       u64 arg1, u64 arg2);
    Result Unknown4053();
    Result Unknown4105();

    Result RequestDownloadApplicationControlDataInBackground(u64 control_source,
                                                             u64 application_id);

    void PushApplicationRecord(HLERequestContext& ctx);
    void ListApplicationTitle(HLERequestContext& ctx);
    void ListApplicationIcon(HLERequestContext& ctx);

private:
    KernelHelpers::ServiceContext service_context;
    Event record_update_system_event;
    Event sd_card_mount_status_event;
    Event gamecard_update_detection_event;
    Event gamecard_mount_status_event;
    Event gamecard_mount_failure_event;
    Event gamecard_waken_ready_event;
    Event unknown_event;
    Event present_event;
};

} // namespace Service::NS
