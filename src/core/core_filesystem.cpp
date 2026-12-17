// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <format>
#include <utility>

#include "core/core.h"
#include "core/file_sys/vfs/vfs_concat.h"

import common;
import common.fs;
import common.types;

namespace Core {

FileSys::VirtualFile GetGameFileFromPath(const FileSys::VirtualFilesystem& vfs,
                                        const std::string& path) {
    if (vfs->GetEntryType(path) == FileSys::VfsEntryType::Directory) {
        const auto dir = vfs->OpenDirectory(path, FileSys::OpenMode::Read);
        return dir ? dir->GetFile("main") : nullptr;
    }

    auto file = vfs->OpenFile(path, FileSys::OpenMode::Read);
    if (!file || file->GetName() != "00") {
        return file;
    }

    // Resolve split parts through the VFS, including providers with opaque document IDs.
    const auto dir = file->GetContainingDirectory();
    if (!dir) {
        return nullptr;
    }
    std::vector<FileSys::VirtualFile> concat{std::move(file)};
    for (u32 i = 1; i < 0x10; ++i) {
        auto next = dir->GetFile(std::format("{:02X}", i));
        if (!next) {
            break;
        }
        concat.push_back(std::move(next));
    }
    return FileSys::ConcatenatedVfsFile::MakeConcatenatedFile(dir->GetName(), std::move(concat));
}

} // namespace Core
