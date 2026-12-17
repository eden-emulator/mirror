// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/file_sys/vfs/vfs.h"

namespace FileSys {

struct OverlayVfsState;

// A session SDMC root: only switch/ has a read-only lower layer. Every returned handle
// stays inside this view, including parent and absolute-path lookups.
class OverlayVfsDirectory final : public VfsDirectory {
public:
    static VirtualDir Create(VirtualDir sdmc, VirtualDir external_switch);
    static VirtualDir CreateForRom(VirtualDir sdmc, const VirtualFile& rom);
    ~OverlayVfsDirectory() override;

    VirtualFile GetFileRelative(std::string_view path) const override;
    VirtualDir GetDirectoryRelative(std::string_view path) const override;
    VirtualFile GetFile(std::string_view name) const override;
    VirtualDir GetSubdirectory(std::string_view name) const override;
    std::vector<VirtualFile> GetFiles() const override;
    std::vector<VirtualDir> GetSubdirectories() const override;
    std::map<std::string, VfsEntryType, std::less<>> GetEntries() const override;
    FileTimeStampRaw GetFileTimeStamp(std::string_view path) const override;
    bool IsWritable() const override;
    bool IsReadable() const override;
    std::string GetName() const override;
    std::string GetFullPath() const override;
    VirtualDir GetParentDirectory() const override;
    VirtualFile CreateFile(std::string_view name) override;
    VirtualFile CreateFileRelative(std::string_view path) override;
    VirtualDir CreateSubdirectory(std::string_view name) override;
    VirtualDir CreateDirectoryRelative(std::string_view path) override;
    bool DeleteFile(std::string_view name) override;
    bool DeleteSubdirectory(std::string_view name) override;
    bool DeleteSubdirectoryRecursive(std::string_view name) override;
    bool CleanSubdirectoryRecursive(std::string_view name) override;
    bool Rename(std::string_view name) override;
    bool RenameFile(std::string_view src, std::string_view dest) override;
    bool RenameDirectory(std::string_view src, std::string_view dest) override;
    std::optional<bool> RenameEntry(std::string_view src, std::string_view dest,
                                    VfsEntryType type) override;

private:
    friend struct OverlayVfsState;
    OverlayVfsDirectory(std::shared_ptr<OverlayVfsState> state, std::string path);

    std::shared_ptr<OverlayVfsState> state;
    std::string path;
};

} // namespace FileSys
