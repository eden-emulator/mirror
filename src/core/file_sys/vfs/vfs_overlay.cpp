// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <mutex>
#include <optional>
#include <set>
#include <utility>

#include "common/fs/path_util.h"
#include "common/logging.h"
#include "core/file_sys/vfs/vfs_overlay.h"
#include "core/file_sys/vfs/vfs_vector.h"

namespace FileSys {
namespace {

constexpr std::string_view TemporaryPrefix = ".eden-overlay-tmp-";

std::string FoldName(std::string_view name) {
    std::string folded{name};
    std::ranges::transform(folded, folded.begin(), [](unsigned char c) {
        return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : static_cast<char>(c);
    });
    return folded;
}

bool ValidName(std::string_view name) {
    if (name.empty() || name == "." || name == ".." ||
        FoldName(name).starts_with(TemporaryPrefix) || name.back() == '.' || name.back() == ' ') {
        return false;
    }
    auto stem = std::string{name.substr(0, name.find('.'))};
    std::ranges::transform(stem, stem.begin(), [](unsigned char c) {
        return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : static_cast<char>(c);
    });
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
        (stem.size() == 4 && (stem.starts_with("COM") || stem.starts_with("LPT")) &&
         stem.back() >= '1' && stem.back() <= '9')) {
        return false;
    }
    return std::ranges::none_of(name, [](unsigned char c) {
        return c < 0x20 || std::string_view{"/\\:*?\"<>|"}.find(c) != std::string_view::npos;
    });
}

std::string Join(std::string_view parent, std::string_view name) {
    return parent.empty() ? std::string{name} : std::string{parent} + '/' + std::string{name};
}

std::string Parent(std::string_view path) {
    const auto pos = path.rfind('/');
    return pos == std::string_view::npos ? std::string{} : std::string{path.substr(0, pos)};
}

std::string Name(std::string_view path) {
    return std::string{path.substr(path.rfind('/') + 1)};
}

bool Within(std::string_view parent, std::string_view path) {
    return path == parent ||
           (path.starts_with(parent) && path.size() > parent.size() && path[parent.size()] == '/');
}

std::optional<std::string> NormalizePath(std::string_view base, std::string_view path) {
    auto parts = Common::FS::SplitPathComponentsCopy(base);
    for (const auto part : Common::FS::SplitPathComponents(path)) {
        if (part == ".") {
            continue;
        }
        if (part == "..") {
            if (parts.empty()) {
                return std::nullopt;
            }
            parts.pop_back();
        } else if (ValidName(part)) {
            parts.emplace_back(part);
        } else {
            return std::nullopt;
        }
    }
    std::string result;
    for (const auto& part : parts) {
        result = Join(result, part);
    }
    return result;
}

struct Entry {
    VfsEntryType type{VfsEntryType::None};
    bool safe{true};
    std::string name;
};

Entry Find(const VirtualDir& dir, std::string_view name) {
    if (!dir) {
        return {};
    }
    Entry result;
    const auto folded = FoldName(name);
    for (const auto& [stored, type] : dir->GetEntries()) {
        if (FoldName(stored) != folded) {
            continue;
        }
        if (result.type != VfsEntryType::None) {
            result.safe = false;
            return result;
        }
        result = {type, ValidName(stored) && !dir->IsSymlink(stored), stored};
    }
    return result;
}

bool CanCreate(const VirtualDir& dir, std::string_view name) {
    // Also reject native aliases that enumeration did not represent (short names, dangling links).
    return dir && !dir->IsSymlink(name) && !dir->GetFile(name) && !dir->GetSubdirectory(name);
}

bool SafeTree(const VirtualDir& dir) {
    if (!dir) {
        return false;
    }
    std::set<std::string, std::less<>> seen;
    for (const auto& [name, type] : dir->GetEntries()) {
        if (!ValidName(name) || dir->IsSymlink(name) || !seen.insert(FoldName(name)).second) {
            return false;
        }
        if (type == VfsEntryType::Directory) {
            const auto child = dir->GetSubdirectory(name);
            if (!child || !SafeTree(child)) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

class OverlayVfsFile final : public VfsFile {
public:
    OverlayVfsFile(std::shared_ptr<OverlayVfsState> state_, std::string path_, VirtualFile backing_,
                   bool upper_)
        : state{std::move(state_)}, path{std::move(path_)}, backing{std::move(backing_)},
          upper{upper_} {}

    std::string GetName() const override;
    std::size_t GetSize() const override;
    bool Resize(std::size_t size) override;
    bool Flush() override;
    VirtualDir GetContainingDirectory() const override;
    bool IsWritable() const override;
    bool IsReadable() const override;
    std::size_t Read(u8* data, std::size_t length, std::size_t offset) const override;
    std::size_t Write(const u8* data, std::size_t length, std::size_t offset) override;
    bool Rename(std::string_view name) override;

private:
    friend struct OverlayVfsState;
    std::shared_ptr<OverlayVfsState> state;
    std::string path;
    VirtualFile backing;
    bool upper;
};

struct OverlayVfsState : std::enable_shared_from_this<OverlayVfsState> {
    struct Directories {
        VirtualDir upper;
        VirtualDir lower;
    };

    OverlayVfsState(VirtualDir upper_, VirtualDir lower_)
        : upper{std::move(upper_)},
          lower{std::make_shared<VectorVfsDirectory>(std::vector<VirtualFile>{},
                                                     std::vector<VirtualDir>{lower_})} {}

    std::optional<std::string> Resolve(std::string_view base, std::string_view path) const {
        const auto normalized = NormalizePath(base, path);
        if (!normalized) {
            return std::nullopt;
        }
        Directories dirs{upper, lower};
        std::string result;
        for (const auto part : Common::FS::SplitPathComponents(*normalized)) {
            const auto u = Find(dirs.upper, part);
            const auto l = Find(dirs.lower, part);
            const auto& entry = u.type != VfsEntryType::None ? u : l;
            if (!entry.safe) {
                return std::nullopt;
            }
            result = Join(result, entry.type != VfsEntryType::None ? entry.name : part);
            if (entry.type != VfsEntryType::Directory) {
                dirs = {};
                continue;
            }
            dirs.upper =
                u.type == VfsEntryType::Directory ? dirs.upper->GetSubdirectory(u.name) : nullptr;
            dirs.lower = l.type == VfsEntryType::Directory && l.safe
                             ? dirs.lower->GetSubdirectory(l.name)
                             : nullptr;
        }
        return result;
    }

    Directories Layers(std::string_view path) const {
        Directories dirs{upper, lower};
        for (const auto part : Common::FS::SplitPathComponents(path)) {
            const auto u = Find(dirs.upper, part);
            const auto l = Find(dirs.lower, part);
            if (u.type != VfsEntryType::None && (u.type != VfsEntryType::Directory || !u.safe)) {
                return {};
            }
            dirs.upper =
                u.type == VfsEntryType::Directory ? dirs.upper->GetSubdirectory(u.name) : nullptr;
            dirs.lower = l.type == VfsEntryType::Directory && l.safe
                             ? dirs.lower->GetSubdirectory(l.name)
                             : nullptr;
            if (!dirs.upper && !dirs.lower) {
                return {};
            }
        }
        return dirs;
    }

    bool HasLower(std::string_view path) const {
        if (path.empty()) {
            return true;
        }
        auto dir = lower;
        const auto parts = Common::FS::SplitPathComponents(path);
        for (std::size_t i = 0; i < parts.size(); ++i) {
            const auto entry = Find(dir, parts[i]);
            if (entry.type == VfsEntryType::None) {
                return false;
            }
            if (!entry.safe || i + 1 == parts.size()) {
                return true;
            }
            if (entry.type != VfsEntryType::Directory) {
                return false;
            }
            dir = dir->GetSubdirectory(entry.name);
        }
        return false;
    }

    std::map<std::string, VfsEntryType, std::less<>> Entries(std::string_view path) const {
        const auto dirs = Layers(path);
        std::map<std::string, Entry, std::less<>> merged;
        for (const auto& dir : {dirs.lower, dirs.upper}) {
            if (!dir) {
                continue;
            }
            std::set<std::string, std::less<>> seen;
            for (const auto& [name, type] : dir->GetEntries()) {
                const auto folded = FoldName(name);
                if (seen.insert(folded).second) {
                    merged.insert_or_assign(
                        folded, Entry{type, ValidName(name) && !dir->IsSymlink(name), name});
                } else {
                    merged[folded].safe = false;
                }
            }
        }
        std::map<std::string, VfsEntryType, std::less<>> entries;
        for (const auto& [folded, entry] : merged) {
            if (entry.safe) {
                entries.emplace(entry.name, entry.type);
            }
        }
        return entries;
    }

    VirtualDir Directory(const std::string& path) {
        const auto dirs = Layers(path);
        if (!dirs.upper && !dirs.lower) {
            return nullptr;
        }
        if (auto cached = directories[path].lock()) {
            return cached;
        }
        auto dir =
            std::shared_ptr<OverlayVfsDirectory>(new OverlayVfsDirectory(shared_from_this(), path));
        directories[path] = dir;
        return dir;
    }

    VirtualFile File(const std::string& path) {
        if (path.empty()) {
            return nullptr;
        }
        const auto dirs = Layers(Parent(path));
        const auto name = Name(path);
        const auto u = Find(dirs.upper, name);
        const auto l = Find(dirs.lower, name);
        const bool in_upper = u.type != VfsEntryType::None;
        const auto entry = in_upper ? u : l;
        if (entry.type != VfsEntryType::File || !entry.safe) {
            return nullptr;
        }
        if (auto cached = files[path].lock()) {
            return cached;
        }
        auto backing = (in_upper ? dirs.upper : dirs.lower)->GetFile(entry.name);
        if (!backing) {
            return nullptr;
        }
        auto file = std::make_shared<OverlayVfsFile>(shared_from_this(), path, std::move(backing),
                                                     in_upper);
        files[path] = file;
        return file;
    }

    VirtualDir EnsureUpper(const std::string& path) {
        auto dir = upper;
        std::string current;
        for (const auto part : Common::FS::SplitPathComponents(path)) {
            const auto dirs = Layers(current);
            const auto u = Find(dir, part);
            const auto l = Find(dirs.lower, part);
            if (u.type == VfsEntryType::Directory && u.safe) {
                dir = dir->GetSubdirectory(u.name);
            } else if (u.type == VfsEntryType::None &&
                       (l.type == VfsEntryType::None ||
                        (l.type == VfsEntryType::Directory && l.safe)) &&
                       CanCreate(dir, part)) {
                dir = dir->CreateSubdirectory(part);
            } else {
                return nullptr;
            }
            if (!dir) {
                return nullptr;
            }
            current = Join(current, part);
        }
        return dir;
    }

    VirtualFile CreateFile(const std::string& path) {
        if (path.empty()) {
            return nullptr;
        }
        if (auto file = File(path)) {
            return file->Resize(0) ? file : nullptr;
        }
        const auto existing = Layers(path);
        if (existing.upper || existing.lower) {
            return nullptr;
        }
        const auto dir = EnsureUpper(Parent(path));
        const auto name = Name(path);
        if (!CanCreate(dir, name)) {
            return nullptr;
        }
        if (!dir->CreateFile(name)) {
            return nullptr;
        }
        return File(path);
    }

    bool CopyUp(OverlayVfsFile& file, bool preserve) {
        if (file.upper) {
            return true;
        }
        const auto dir = EnsureUpper(Parent(file.path));
        const auto name = Name(file.path);
        if (!dir || !CanCreate(dir, name)) {
            LOG_ERROR(Service_FS, "SDMC overlay cannot copy up {}", file.path);
            return false;
        }
        std::string temporary;
        for (unsigned attempt = 0; attempt < 64; ++attempt) {
            auto candidate = std::string{TemporaryPrefix} + std::to_string(++next_temporary);
            if (Find(dir, candidate).type == VfsEntryType::None && CanCreate(dir, candidate)) {
                temporary = std::move(candidate);
                break;
            }
        }
        if (temporary.empty()) {
            LOG_ERROR(Service_FS, "SDMC overlay cannot allocate a temporary for {}", file.path);
            return false;
        }

        auto output = dir->CreateFile(temporary);
        const bool copied = output &&
                            (!preserve || VfsRawCopy(file.backing, output, 1024 * 1024)) &&
                            output->Flush();
        // Close buffered/native handles before publishing, including on Windows.
        output.reset();
        if (!copied || !dir->RenameFile(temporary, name)) {
            if (!dir->DeleteFile(temporary)) {
                LOG_ERROR(Service_FS, "SDMC overlay could not remove temporary {}", temporary);
            }
            LOG_ERROR(Service_FS, "SDMC overlay copy-up failed for {}", file.path);
            return false;
        }
        file.backing = dir->GetFile(name);
        file.upper = true;
        LOG_DEBUG(Service_FS, "SDMC overlay copied up {} (preserve={})", file.path, preserve);
        return file.backing != nullptr;
    }

    bool HasOpenFile(std::string_view path) const {
        return std::ranges::any_of(files, [path](const auto& entry) {
            return Within(path, entry.first) && !entry.second.expired();
        });
    }

    bool Remove(const std::string& path, bool directory, bool recursive, bool clean = false) {
        if (path.empty() || HasLower(path)) {
            LOG_WARNING(Service_FS, "SDMC overlay deletion requires a whiteout: {}", path);
            return false;
        }
        const auto dirs = Layers(Parent(path));
        const auto name = Name(path);
        const auto entry = Find(dirs.upper, name);
        if (!entry.safe ||
            entry.type != (directory ? VfsEntryType::Directory : VfsEntryType::File) ||
            HasOpenFile(path)) {
            return false;
        }
        if (!directory) {
            files.erase(path);
            return dirs.upper->DeleteFile(name);
        }
        if (recursive && !SafeTree(dirs.upper->GetSubdirectory(name))) {
            return false;
        }
        return clean       ? dirs.upper->CleanSubdirectoryRecursive(name)
               : recursive ? dirs.upper->DeleteSubdirectoryRecursive(name)
                           : dirs.upper->DeleteSubdirectory(name);
    }

    bool Rename(std::string src, std::string dest, bool directory) {
        if (src.empty() || dest.empty() || HasLower(src)) {
            LOG_WARNING(Service_FS, "SDMC overlay rename requires a whiteout: {} -> {}", src, dest);
            return false;
        }
        const auto from = Layers(Parent(src));
        const auto entry = Find(from.upper, Name(src));
        if (!entry.safe ||
            entry.type != (directory ? VfsEntryType::Directory : VfsEntryType::File)) {
            return false;
        }
        if (src == dest) {
            return true;
        }
        if (Within(src, dest) || HasOpenFile(dest)) {
            return false;
        }
        const auto to = Layers(Parent(dest));
        if (!to.upper && !to.lower) {
            return false;
        }
        const auto u = Find(to.upper, Name(dest));
        const auto l = Find(to.lower, Name(dest));
        const auto target = u.type != VfsEntryType::None ? u : l;
        if (!target.safe || (target.type != VfsEntryType::None &&
                             (directory || target.type != VfsEntryType::File))) {
            return false;
        }
        if (directory && !SafeTree(from.upper->GetSubdirectory(Name(src)))) {
            return false;
        }
        const auto parent = EnsureUpper(Parent(dest));
        if (!parent || (u.type == VfsEntryType::None && !CanCreate(parent, Name(dest)))) {
            return false;
        }

        std::vector<std::shared_ptr<OverlayVfsFile>> moving_files;
        for (const auto& [path, weak] : files) {
            if (Within(src, path)) {
                if (auto file = weak.lock()) {
                    if (!file->backing || !file->backing->Flush()) {
                        return false;
                    }
                    moving_files.push_back(std::move(file));
                }
            }
        }
        for (const auto& file : moving_files) {
            file->backing.reset();
        }
        const bool renamed =
            directory ? upper->RenameDirectory(src, dest) : upper->RenameFile(src, dest);
        for (const auto& file : moving_files) {
            files.erase(file->path);
            if (renamed) {
                file->path = dest + file->path.substr(src.size());
            }
            file->backing = upper->GetFileRelative(file->path);
            files[file->path] = file;
        }
        if (renamed) {
            std::vector<std::shared_ptr<OverlayVfsDirectory>> moving_dirs;
            for (const auto& [path, weak] : directories) {
                if (Within(src, path)) {
                    if (auto dir = weak.lock()) {
                        moving_dirs.push_back(std::move(dir));
                    }
                }
            }
            for (const auto& dir : moving_dirs) {
                directories.erase(dir->path);
                dir->path = dest + dir->path.substr(src.size());
                directories[dir->path] = dir;
            }
        }
        return renamed;
    }

    // One lock also serializes lookups with publication and concurrent copy-up attempts.
    std::recursive_mutex mutex;
    VirtualDir upper;
    VirtualDir lower;
    std::map<std::string, std::weak_ptr<OverlayVfsFile>, std::less<>> files;
    std::map<std::string, std::weak_ptr<OverlayVfsDirectory>, std::less<>> directories;
    u64 next_temporary{};
};

std::string OverlayVfsFile::GetName() const {
    std::scoped_lock lock{state->mutex};
    return Name(path);
}

std::size_t OverlayVfsFile::GetSize() const {
    std::scoped_lock lock{state->mutex};
    return backing ? backing->GetSize() : 0;
}

bool OverlayVfsFile::Resize(std::size_t size) {
    std::scoped_lock lock{state->mutex};
    if (!upper && size == 0) {
        return state->CopyUp(*this, false);
    }
    return state->CopyUp(*this, true) && backing && backing->IsWritable() && backing->Resize(size);
}

bool OverlayVfsFile::Flush() {
    std::scoped_lock lock{state->mutex};
    return backing && (!upper || backing->Flush());
}

VirtualDir OverlayVfsFile::GetContainingDirectory() const {
    std::scoped_lock lock{state->mutex};
    return state->Directory(Parent(path));
}

bool OverlayVfsFile::IsWritable() const {
    return state->upper->IsWritable();
}

bool OverlayVfsFile::IsReadable() const {
    std::scoped_lock lock{state->mutex};
    return backing && backing->IsReadable();
}

std::size_t OverlayVfsFile::Read(u8* data, std::size_t length, std::size_t offset) const {
    std::scoped_lock lock{state->mutex};
    return backing ? backing->Read(data, length, offset) : 0;
}

std::size_t OverlayVfsFile::Write(const u8* data, std::size_t length, std::size_t offset) {
    std::scoped_lock lock{state->mutex};
    if (length == 0) {
        return 0;
    }
    return state->CopyUp(*this, true) && backing && backing->IsWritable()
               ? backing->Write(data, length, offset)
               : 0;
}

bool OverlayVfsFile::Rename(std::string_view name) {
    std::scoped_lock lock{state->mutex};
    const auto dest = ValidName(name) ? state->Resolve(Parent(path), name) : std::nullopt;
    return dest && state->Rename(path, *dest, false);
}

OverlayVfsDirectory::OverlayVfsDirectory(std::shared_ptr<OverlayVfsState> state_, std::string path_)
    : state{std::move(state_)}, path{std::move(path_)} {}

OverlayVfsDirectory::~OverlayVfsDirectory() = default;

VirtualDir OverlayVfsDirectory::Create(VirtualDir sdmc, VirtualDir external_switch) {
    if (!sdmc || !external_switch || !sdmc->IsWritable() || !external_switch->IsReadable() ||
        external_switch->GetName() != "switch") {
        return nullptr;
    }
    const auto upper_path = sdmc->GetCanonicalHostPath();
    const auto lower_path = external_switch->GetCanonicalHostPath();
    if (sdmc == external_switch ||
        (upper_path && lower_path &&
         (Within(*upper_path, *lower_path) || Within(*lower_path, *upper_path)))) {
        LOG_ERROR(Service_FS, "SDMC overlay rejected overlapping backing trees");
        return nullptr;
    }
    return std::make_shared<OverlayVfsState>(std::move(sdmc), std::move(external_switch))
        ->Directory("");
}

VirtualDir OverlayVfsDirectory::CreateForRom(VirtualDir sdmc, const VirtualFile& rom) {
    const auto parent = rom ? rom->GetContainingDirectory() : nullptr;
    if (!parent || !sdmc) {
        LOG_DEBUG(Service_FS, "SDMC overlay discovery: ROM has no accessible parent directory");
        return nullptr;
    }
    if (!parent->IsReadable()) {
        LOG_WARNING(Service_FS,
                    "SDMC overlay discovery unavailable: cannot enumerate ROM parent for {}",
                    rom->GetFullPath());
        return nullptr;
    }
    if (parent->IsSymlink("switch")) {
        LOG_WARNING(Service_FS, "SDMC overlay rejected linked switch directory beside {}",
                    rom->GetFullPath());
        return nullptr;
    }
    auto external = parent->GetSubdirectory("switch");
    if (!external) {
        LOG_DEBUG(Service_FS, "SDMC overlay: no adjacent switch directory for {}",
                  rom->GetFullPath());
        return nullptr;
    }
    auto session_root = OverlayVfsDirectory::Create(sdmc, external);
    if (!session_root) {
        LOG_WARNING(Service_FS, "SDMC overlay initialization failed: upper={}, lower={}",
                    sdmc->GetFullPath(), external->GetFullPath());
        return nullptr;
    }
    LOG_INFO(Service_FS, "SDMC session overlay initialized: upper={}/switch, lower={}",
             sdmc->GetFullPath(), external->GetFullPath());
    return session_root;
}

VirtualFile OverlayVfsDirectory::GetFileRelative(std::string_view relative) const {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved ? state->File(*resolved) : nullptr;
}

VirtualDir OverlayVfsDirectory::GetDirectoryRelative(std::string_view relative) const {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved ? state->Directory(*resolved) : nullptr;
}

VirtualFile OverlayVfsDirectory::GetFile(std::string_view name) const {
    return GetFileRelative(name);
}

VirtualDir OverlayVfsDirectory::GetSubdirectory(std::string_view name) const {
    return GetDirectoryRelative(name);
}

std::map<std::string, VfsEntryType, std::less<>> OverlayVfsDirectory::GetEntries() const {
    std::scoped_lock lock{state->mutex};
    return state->Entries(path);
}

std::vector<VirtualFile> OverlayVfsDirectory::GetFiles() const {
    std::scoped_lock lock{state->mutex};
    std::vector<VirtualFile> result;
    for (const auto& [name, type] : state->Entries(path)) {
        if (type == VfsEntryType::File) {
            if (auto file = state->File(Join(path, name))) {
                result.push_back(std::move(file));
            }
        }
    }
    return result;
}

std::vector<VirtualDir> OverlayVfsDirectory::GetSubdirectories() const {
    std::scoped_lock lock{state->mutex};
    std::vector<VirtualDir> result;
    for (const auto& [name, type] : state->Entries(path)) {
        if (type == VfsEntryType::Directory) {
            if (auto dir = state->Directory(Join(path, name))) {
                result.push_back(std::move(dir));
            }
        }
    }
    return result;
}

FileTimeStampRaw OverlayVfsDirectory::GetFileTimeStamp(std::string_view relative) const {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    if (!resolved || resolved->empty()) {
        return {};
    }
    const auto dirs = state->Layers(Parent(*resolved));
    const auto name = Name(*resolved);
    for (const auto& dir : {dirs.upper, dirs.lower}) {
        const auto entry = Find(dir, name);
        if (entry.type != VfsEntryType::None) {
            return entry.safe ? dir->GetFileTimeStamp(entry.name) : FileTimeStampRaw{};
        }
    }
    return {};
}

bool OverlayVfsDirectory::IsWritable() const {
    return state->upper->IsWritable();
}

bool OverlayVfsDirectory::IsReadable() const {
    return true;
}

std::string OverlayVfsDirectory::GetName() const {
    std::scoped_lock lock{state->mutex};
    return path.empty() ? "sdmc:" : Name(path);
}

std::string OverlayVfsDirectory::GetFullPath() const {
    std::scoped_lock lock{state->mutex};
    return "sdmc:/" + path;
}

VirtualDir OverlayVfsDirectory::GetParentDirectory() const {
    std::scoped_lock lock{state->mutex};
    return path.empty() ? nullptr : state->Directory(Parent(path));
}

VirtualFile OverlayVfsDirectory::CreateFile(std::string_view name) {
    return CreateFileRelative(name);
}

VirtualFile OverlayVfsDirectory::CreateFileRelative(std::string_view relative) {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved ? state->CreateFile(*resolved) : nullptr;
}

VirtualDir OverlayVfsDirectory::CreateSubdirectory(std::string_view name) {
    return CreateDirectoryRelative(name);
}

VirtualDir OverlayVfsDirectory::CreateDirectoryRelative(std::string_view relative) {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved && state->EnsureUpper(*resolved) ? state->Directory(*resolved) : nullptr;
}

bool OverlayVfsDirectory::DeleteFile(std::string_view relative) {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved && state->Remove(*resolved, false, false);
}

bool OverlayVfsDirectory::DeleteSubdirectory(std::string_view relative) {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved && state->Entries(*resolved).empty() && state->Remove(*resolved, true, false);
}

bool OverlayVfsDirectory::DeleteSubdirectoryRecursive(std::string_view relative) {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved && state->Remove(*resolved, true, true);
}

bool OverlayVfsDirectory::CleanSubdirectoryRecursive(std::string_view relative) {
    std::scoped_lock lock{state->mutex};
    const auto resolved = state->Resolve(path, relative);
    return resolved && state->Remove(*resolved, true, true, true);
}

bool OverlayVfsDirectory::Rename(std::string_view name) {
    std::scoped_lock lock{state->mutex};
    const auto dest = ValidName(name) ? state->Resolve(Parent(path), name) : std::nullopt;
    return dest && state->Rename(path, *dest, true);
}

bool OverlayVfsDirectory::RenameFile(std::string_view src, std::string_view dest) {
    std::scoped_lock lock{state->mutex};
    const auto from = state->Resolve(path, src);
    const auto to = state->Resolve(path, dest);
    return from && to && state->Rename(*from, *to, false);
}

bool OverlayVfsDirectory::RenameDirectory(std::string_view src, std::string_view dest) {
    std::scoped_lock lock{state->mutex};
    const auto from = state->Resolve(path, src);
    const auto to = state->Resolve(path, dest);
    return from && to && state->Rename(*from, *to, true);
}

std::optional<bool> OverlayVfsDirectory::RenameEntry(std::string_view src, std::string_view dest,
                                                     VfsEntryType type) {
    return type == VfsEntryType::Directory ? RenameDirectory(src, dest) : RenameFile(src, dest);
}

} // namespace FileSys
