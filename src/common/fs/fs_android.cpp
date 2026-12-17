// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2023 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include "common/assert.h"

#include <string>
#include <optional>
#include <jni.h>

module common.fs;

import :android;

import common;
import common.android;
import common.types;

namespace Common::FS::Android {

namespace {
jmethodID s_get_document_entry;
jmethodID s_get_document_children;
jfieldID s_document_uri;
jfieldID s_document_name;
jfieldID s_document_mime_type;
jfieldID s_document_size;

DocumentEntry ReadDocumentEntry(JNIEnv* env, jobject document) {
    const auto uri = static_cast<jstring>(env->GetObjectField(document, s_document_uri));
    const auto name = static_cast<jstring>(env->GetObjectField(document, s_document_name));
    const auto mime = static_cast<jstring>(env->GetObjectField(document, s_document_mime_type));
    const auto size = env->GetLongField(document, s_document_size);
    DocumentEntry result{
        Common::Android::GetJString(env, uri), Common::Android::GetJString(env, name),
        Common::Android::GetJString(env, mime) == "vnd.android.document/directory",
        size >= 0 ? std::optional<std::uint64_t>{static_cast<std::uint64_t>(size)} : std::nullopt};
    env->DeleteLocalRef(uri);
    env->DeleteLocalRef(name);
    env->DeleteLocalRef(mime);
    return result;
}
} // namespace

void RegisterCallbacks(JNIEnv* env, jclass clazz) {
    env->GetJavaVM(&g_jvm);
    native_library = clazz;

    s_get_parent_directory = env->GetStaticMethodID(native_library, "getParentDirectory",
                                                    "(Ljava/lang/String;)Ljava/lang/String;");
    s_get_filename = env->GetStaticMethodID(native_library, "getFilename",
                                            "(Ljava/lang/String;)Ljava/lang/String;");
    s_get_size = env->GetStaticMethodID(native_library, "getSize", "(Ljava/lang/String;)J");
    s_is_directory = env->GetStaticMethodID(native_library, "isDirectory", "(Ljava/lang/String;)Z");
    s_file_exists = env->GetStaticMethodID(native_library, "exists", "(Ljava/lang/String;)Z");
    s_open_content_uri = env->GetStaticMethodID(native_library, "openContentUri",
                                                "(Ljava/lang/String;Ljava/lang/String;)I");
    s_get_document_entry =
        env->GetStaticMethodID(native_library, "getDocumentEntry",
                               "(Ljava/lang/String;)Lorg/yuzu/yuzu_emu/utils/SafDocumentEntry;");
    s_get_document_children =
        env->GetStaticMethodID(native_library, "getDocumentChildren",
                               "(Ljava/lang/String;)[Lorg/yuzu/yuzu_emu/utils/SafDocumentEntry;");
    const auto document = env->FindClass("org/yuzu/yuzu_emu/utils/SafDocumentEntry");
    s_document_uri = env->GetFieldID(document, "uri", "Ljava/lang/String;");
    s_document_name = env->GetFieldID(document, "name", "Ljava/lang/String;");
    s_document_mime_type = env->GetFieldID(document, "mimeType", "Ljava/lang/String;");
    s_document_size = env->GetFieldID(document, "size", "J");
    env->DeleteLocalRef(document);
}

void UnRegisterCallbacks() {
    s_get_parent_directory = nullptr;
    s_get_filename = nullptr;

    s_get_size = nullptr;
    s_is_directory = nullptr;
    s_file_exists = nullptr;

    s_open_content_uri = nullptr;
    s_get_document_entry = nullptr;
    s_get_document_children = nullptr;
    s_document_uri = nullptr;
    s_document_name = nullptr;
    s_document_mime_type = nullptr;
    s_document_size = nullptr;
}

bool IsContentUri(const std::string& path) {
    constexpr std::string_view prefix = "content://";
    if (path.size() < prefix.size()) [[unlikely]] {
        return false;
    }

    return path.find(prefix) == 0;
}

s32 OpenContentUri(const std::string& filepath, OpenMode openmode) {
    if (s_open_content_uri == nullptr)
        return -1;

    const char* mode = "";
    switch (openmode) {
    case OpenMode::Read:
        mode = "r";
        break;
    default:
        UNIMPLEMENTED();
        return -1;
    }
    auto env = Common::Android::GetEnvForThread();
    jstring j_filepath = Common::Android::ToJString(env, filepath);
    jstring j_mode = Common::Android::ToJString(env, mode);
    const auto result =
        env->CallStaticIntMethod(native_library, s_open_content_uri, j_filepath, j_mode);
    env->DeleteLocalRef(j_filepath);
    env->DeleteLocalRef(j_mode);
    return result;
}

u64 GetSize(const std::string& filepath) {
    if (s_get_size == nullptr) {
        return 0;
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, filepath);
    const auto result =
        static_cast<u64>(env->CallStaticLongMethod(native_library, s_get_size, path));
    env->DeleteLocalRef(path);
    return result;
}

bool IsDirectory(const std::string& filepath) {
    if (s_is_directory == nullptr) {
        return 0;
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, filepath);
    const auto result = env->CallStaticBooleanMethod(native_library, s_is_directory, path);
    env->DeleteLocalRef(path);
    return result;
}

bool Exists(const std::string& filepath) {
    if (s_file_exists == nullptr) {
        return 0;
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, filepath);
    const auto result = env->CallStaticBooleanMethod(native_library, s_file_exists, path);
    env->DeleteLocalRef(path);
    return result;
}

std::string GetParentDirectory(const std::string& filepath) {
    if (s_get_parent_directory == nullptr) {
        return "";
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, filepath);
    jstring j_return = static_cast<jstring>(
        env->CallStaticObjectMethod(native_library, s_get_parent_directory, path));
    const auto result = Common::Android::GetJString(env, j_return);
    env->DeleteLocalRef(path);
    env->DeleteLocalRef(j_return);
    return result;
}

std::string GetFilename(const std::string& filepath) {
    if (s_get_filename == nullptr) {
        return "";
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, filepath);
    jstring j_return =
        static_cast<jstring>(env->CallStaticObjectMethod(native_library, s_get_filename, path));
    const auto result = Common::Android::GetJString(env, j_return);
    env->DeleteLocalRef(path);
    env->DeleteLocalRef(j_return);
    return result;
}

std::optional<DocumentEntry> GetDocumentEntry(const std::string& uri) {
    if (!s_get_document_entry) {
        return std::nullopt;
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, uri);
    const auto document = env->CallStaticObjectMethod(native_library, s_get_document_entry, path);
    env->DeleteLocalRef(path);
    if (!document) {
        return std::nullopt;
    }
    auto result = ReadDocumentEntry(env, document);
    env->DeleteLocalRef(document);
    return result;
}

std::optional<std::vector<DocumentEntry>> GetDocumentChildren(const std::string& uri) {
    if (!s_get_document_children) {
        return std::nullopt;
    }
    auto env = Common::Android::GetEnvForThread();
    const auto path = Common::Android::ToJString(env, uri);
    const auto documents = static_cast<jobjectArray>(
        env->CallStaticObjectMethod(native_library, s_get_document_children, path));
    env->DeleteLocalRef(path);
    if (!documents) {
        return std::nullopt;
    }
    std::vector<DocumentEntry> result;
    const auto count = env->GetArrayLength(documents);
    result.reserve(count);
    for (jsize i = 0; i < count; ++i) {
        const auto document = env->GetObjectArrayElement(documents, i);
        result.push_back(ReadDocumentEntry(env, document));
        env->DeleteLocalRef(document);
    }
    env->DeleteLocalRef(documents);
    return result;
}

} // namespace Common::FS::Android
