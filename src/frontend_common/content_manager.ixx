// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: 2024 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

import common.types;

export module frontend.content;

extern "C++" {
namespace Core {
class System;
}

namespace FileSys {
class ManualContentProvider;
class RegisteredCache;
class VfsFilesystem;
enum class TitleType : u8;
}

namespace Service::FileSystem {
class FileSystemController;
}
}

export namespace ContentManager {

enum class InstallResult {
    Success,
    Overwrite,
    Failure,
    BaseInstallAttempted,
};

enum class GameVerificationResult {
    Success,
    Failed,
    NotImplemented,
};

bool RemoveDLC(const Service::FileSystem::FileSystemController& fs_controller, u64 title_id);
size_t RemoveAllDLC(Core::System& system, u64 program_id);
bool RemoveUpdate(const Service::FileSystem::FileSystemController& fs_controller, u64 program_id);
bool RemoveBaseContent(const Service::FileSystem::FileSystemController& fs_controller,
                       u64 program_id);
bool RemoveMod(const Service::FileSystem::FileSystemController& fs_controller, u64 program_id,
               const std::string& mod_name);

InstallResult InstallNSP(Core::System& system, FileSys::VfsFilesystem& vfs,
                         const std::string& filename,
                         const std::function<bool(size_t, size_t)>& callback);
InstallResult InstallNCA(FileSys::VfsFilesystem& vfs, const std::string& filename,
                         FileSys::RegisteredCache& registered_cache, FileSys::TitleType title_type,
                         const std::function<bool(size_t, size_t)>& callback);

std::vector<std::string> VerifyInstalledContents(
    Core::System& system, FileSys::ManualContentProvider& provider,
    const std::function<bool(size_t, size_t)>& callback, bool firmware_only = false);
GameVerificationResult VerifyGameContents(Core::System& system, const std::string& game_path,
                                          const std::function<bool(size_t, size_t)>& callback);

bool AreKeysPresent();

} // namespace ContentManager
