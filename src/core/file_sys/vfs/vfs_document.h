// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/file_sys/vfs/vfs.h"

namespace FileSys {

struct VfsDocumentEntry {
    std::string id;
    std::string name;
    VfsEntryType type;
    std::optional<u64> size;
};

// Identifiers are opaque. Providers resolve relationships within their existing read grant;
// neither this adapter nor its callers construct identifiers from display names.
class VfsDocumentProvider {
public:
    virtual ~VfsDocumentProvider() = default;
    virtual std::optional<VfsDocumentEntry> GetEntry(std::string_view id) const = 0;
    virtual std::optional<std::string> GetParent(std::string_view id) const = 0;
    virtual std::optional<std::vector<VfsDocumentEntry>> GetChildren(std::string_view id) const = 0;
    virtual VirtualFile OpenFile(std::string_view id) const = 0;
};

class DocumentVfsDirectory final : public ReadOnlyVfsDirectory,
                                   public std::enable_shared_from_this<DocumentVfsDirectory> {
public:
    static VirtualDir Open(std::shared_ptr<VfsDocumentProvider> provider, std::string_view id);

    std::string GetName() const override;
    std::string GetFullPath() const override;
    VirtualDir GetParentDirectory() const override;
    bool IsReadable() const override;
    VirtualFile GetFile(std::string_view name) const override;
    VirtualDir GetSubdirectory(std::string_view name) const override;
    std::vector<VirtualFile> GetFiles() const override;
    std::vector<VirtualDir> GetSubdirectories() const override;
    std::map<std::string, VfsEntryType, std::less<>> GetEntries() const override;
    std::optional<bool> RenameEntry(std::string_view src, std::string_view dest,
                                    VfsEntryType type) override;

private:
    using Children = std::map<std::string, VfsDocumentEntry, std::less<>>;
    struct State;
    static VirtualDir Open(std::shared_ptr<State> state, std::string_view id);
    DocumentVfsDirectory(std::shared_ptr<State> state, VfsDocumentEntry entry,
                         VirtualDir parent = {}, std::vector<std::string> ancestors = {});
    bool IsAncestor(std::string_view id) const;

    std::shared_ptr<State> state;
    VfsDocumentEntry entry;
    VirtualDir parent;
    std::vector<std::string> ancestors;
};

} // namespace FileSys
