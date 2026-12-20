// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>

#include "qt_common/qt_string_lookup.h"

import common.types;

import frontend.data;

namespace QtCommon::Content {

//
bool CheckGameFirmware(u64 program_id);

enum class FirmwareInstallResult {
    Success,
    NoNCAs,
    FailedDelete,
    FailedCopy,
    FailedCorrupted,
};

inline const QString GetFirmwareInstallResultString(FirmwareInstallResult result) {
    return LOOKUP_ENUM(result, FwInstallSuccess);
}

void InstallFirmware(const QString& location, bool recursive);
QString UnzipFirmwareToTmp(const QString& location);

bool CheckKeys();
void InstallFirmware();
void InstallFirmwareZip();

// Keys //
void InstallKeys();

// Content //
void VerifyGameContents(const std::string& game_path);
void VerifyInstalledContents();

void ClearDataDir(FrontendCommon::DataManager::DataDir dir, const std::string& user_id = "");
void ExportDataDir(FrontendCommon::DataManager::DataDir dir, const std::string& user_id = "",
                   const QString& name = QStringLiteral("export"),
                   std::function<void()> callback = {});
void ImportDataDir(FrontendCommon::DataManager::DataDir dir, const std::string& user_id = "",
                   std::function<void()> callback = {});

// Loader //
void configureFilesystemProvider(const std::string& filepath);

// Profiles //
void FixProfiles();
} // namespace QtCommon::Content
