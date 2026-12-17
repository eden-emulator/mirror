// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <mutex>
#include <set>
#include <utility>
#include "core/file_sys/vfs/vfs_document.h"

namespace FileSys {
namespace {

bool ValidDocumentName(std::string_view name) {
    return !name.empty() && name != "." && name != ".." &&
           name.find_first_of("/\\") == std::string_view::npos &&
           name.find('\0') == std::string_view::npos;
}

class DocumentVfsFile final : public VfsFile {
public:
    DocumentVfsFile(VirtualFile file_, VfsDocumentEntry entry_, VirtualDir parent_)
        : file{std::move(file_)}, entry{std::move(entry_)}, parent{std::move(parent_)} {}

    std::string GetName() const override {
        return entry.name;
    }
    std::string GetFullPath() const override {
        return entry.id;
    }
    std::size_t GetSize() const override {
        return entry.size ? *entry.size : file->GetSize();
    }
    VirtualDir GetContainingDirectory() const override {
        return parent;
    }
    bool IsReadable() const override {
        return file->IsReadable();
    }
    bool IsWritable() const override {
        return false;
    }
    bool Resize(std::size_t) override {
        return false;
    }
    bool Rename(std::string_view) override {
        return false;
    }
    std::size_t Write(const u8*, std::size_t, std::size_t) override {
        return 0;
    }
    std::size_t Read(u8* data, std::size_t length, std::size_t offset) const override {
        return file->Read(data, length, offset);
    }

private:
    VirtualFile file;
    VfsDocumentEntry entry;
    VirtualDir parent;
};

} // namespace

struct DocumentVfsDirectory::State {
    explicit State(std::shared_ptr<VfsDocumentProvider> provider_)
        : provider{std::move(provider_)} {}

    std::shared_ptr<const Children> GetChildren(std::string_view id) {
        std::scoped_lock lock{mutex};
        auto [it, inserted] = children.try_emplace(std::string{id});
        if (inserted) {
            const auto entries = provider->GetChildren(id);
            if (entries) {
                auto listing = std::make_shared<Children>();
                std::set<std::string, std::less<>> ambiguous;
                for (const auto& child : *entries) {
                    if (child.id.empty() || !ValidDocumentName(child.name) ||
                        (child.type != VfsEntryType::File &&
                         child.type != VfsEntryType::Directory)) {
                        continue;
                    }
                    if (!listing->emplace(child.name, child).second) {
                        ambiguous.insert(child.name);
                    }
                }
                for (const auto& name : ambiguous) {
                    listing->erase(name);
                }
                it->second = std::move(listing);
            }
        }
        return it->second;
    }

    std::shared_ptr<VfsDocumentProvider> provider;
    std::mutex mutex;
    std::map<std::string, std::shared_ptr<const Children>, std::less<>> children;
};

VirtualDir DocumentVfsDirectory::Open(std::shared_ptr<VfsDocumentProvider> provider,
                                      std::string_view id) {
    return provider ? Open(std::make_shared<State>(std::move(provider)), id) : nullptr;
}

VirtualDir DocumentVfsDirectory::Open(std::shared_ptr<State> state, std::string_view id) {
    auto entry = state->provider->GetEntry(id);
    if (!entry || entry->id.empty() || entry->type != VfsEntryType::Directory) {
        return nullptr;
    }
    return VirtualDir{new DocumentVfsDirectory{std::move(state), std::move(*entry)}};
}

DocumentVfsDirectory::DocumentVfsDirectory(std::shared_ptr<State> state_, VfsDocumentEntry entry_,
                                           VirtualDir parent_, std::vector<std::string> ancestors_)
    : state{std::move(state_)}, entry{std::move(entry_)}, parent{std::move(parent_)},
      ancestors{std::move(ancestors_)} {
    ancestors.push_back(entry.id);
}

std::string DocumentVfsDirectory::GetName() const {
    return entry.name;
}

std::string DocumentVfsDirectory::GetFullPath() const {
    return entry.id;
}

VirtualDir DocumentVfsDirectory::GetParentDirectory() const {
    if (parent) {
        return parent;
    }
    const auto id = state->provider->GetParent(entry.id);
    return id && *id != entry.id ? Open(state, *id) : nullptr;
}

bool DocumentVfsDirectory::IsAncestor(std::string_view id) const {
    return std::ranges::find(ancestors, id) != ancestors.end();
}

bool DocumentVfsDirectory::IsReadable() const {
    return state->GetChildren(entry.id) != nullptr;
}

VirtualFile DocumentVfsDirectory::GetFile(std::string_view name) const {
    const auto children = state->GetChildren(entry.id);
    if (!children) {
        return nullptr;
    }
    const auto it = children->find(name);
    if (it == children->end() || it->second.type != VfsEntryType::File ||
        IsAncestor(it->second.id)) {
        return nullptr;
    }
    auto file = state->provider->OpenFile(it->second.id);
    return file ? std::make_shared<DocumentVfsFile>(
                      std::move(file), it->second,
                      std::const_pointer_cast<DocumentVfsDirectory>(shared_from_this()))
                : nullptr;
}

VirtualDir DocumentVfsDirectory::GetSubdirectory(std::string_view name) const {
    if (name == ".") {
        return std::const_pointer_cast<DocumentVfsDirectory>(shared_from_this());
    }
    if (name == "..") {
        return GetParentDirectory();
    }
    const auto children = state->GetChildren(entry.id);
    if (!children) {
        return nullptr;
    }
    const auto it = children->find(name);
    if (it == children->end() || it->second.type != VfsEntryType::Directory ||
        IsAncestor(it->second.id)) {
        return nullptr;
    }
    return VirtualDir{new DocumentVfsDirectory{
        state, it->second, std::const_pointer_cast<DocumentVfsDirectory>(shared_from_this()),
        ancestors}};
}

std::vector<VirtualFile> DocumentVfsDirectory::GetFiles() const {
    std::vector<VirtualFile> result;
    for (const auto& [name, type] : GetEntries()) {
        if (type == VfsEntryType::File) {
            if (auto file = GetFile(name)) {
                result.push_back(std::move(file));
            }
        }
    }
    return result;
}

std::vector<VirtualDir> DocumentVfsDirectory::GetSubdirectories() const {
    std::vector<VirtualDir> result;
    for (const auto& [name, type] : GetEntries()) {
        if (type == VfsEntryType::Directory) {
            result.push_back(GetSubdirectory(name));
        }
    }
    return result;
}

std::map<std::string, VfsEntryType, std::less<>> DocumentVfsDirectory::GetEntries() const {
    std::map<std::string, VfsEntryType, std::less<>> result;
    if (const auto children = state->GetChildren(entry.id)) {
        for (const auto& [name, child] : *children) {
            if (!IsAncestor(child.id)) {
                result.emplace(name, child.type);
            }
        }
    }
    return result;
}

std::optional<bool> DocumentVfsDirectory::RenameEntry(std::string_view, std::string_view,
                                                      VfsEntryType) {
    return false;
}

} // namespace FileSys
