// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2023 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <jni.h>

export module common.fs:android;

export namespace Common::FS::Android {

inline JavaVM* g_jvm = nullptr;
inline jclass native_library = nullptr;

inline jmethodID s_get_parent_directory;
inline jmethodID s_get_filename;
inline jmethodID s_get_size;
inline jmethodID s_is_directory;
inline jmethodID s_file_exists;
inline jmethodID s_open_content_uri;

enum class OpenMode {
    Read,
    Write,
    ReadWrite,
    WriteAppend,
    WriteTruncate,
    ReadWriteAppend,
    ReadWriteTruncate,
    Never
};

void RegisterCallbacks(JNIEnv* env, jclass clazz);

void UnRegisterCallbacks();

bool IsContentUri(const std::string& path);

int OpenContentUri(const std::string& filepath, OpenMode openmode);
std::uint64_t GetSize(const std::string& filepath);
bool IsDirectory(const std::string& filepath);
bool Exists(const std::string& filepath);
std::string GetParentDirectory(const std::string& filepath);
std::string GetFilename(const std::string& filepath);

struct DocumentEntry {
    std::string uri;
    std::string name;
    bool is_directory;
    std::optional<std::uint64_t> size;
};

std::optional<DocumentEntry> GetDocumentEntry(const std::string& uri);
std::optional<std::vector<DocumentEntry>> GetDocumentChildren(const std::string& uri);

} // namespace Common::FS::Android
