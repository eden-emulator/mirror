// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

module;

#if defined(__MINGW32__) && !defined(__clang__)
#include <filesystem>
#endif

export module common.fs;

export import :file;
export import :fs;
export import :paths;
export import :types;
export import :util;
export import :path_util;
export import :ryujinx;
export import :symlink;

#ifdef __ANDROID__
export import :android;
#endif
