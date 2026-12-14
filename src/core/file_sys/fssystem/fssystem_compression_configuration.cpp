// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2023 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>

#include "core/file_sys/fssystem/fssystem_compression_configuration.h"

import common.compression;

namespace FileSys {

namespace {

Result DecompressLz4(void* dst, size_t dst_size, const void* src, size_t src_size) {
    auto result = Common::Compression::DecompressDataLZ4(dst, dst_size, src, src_size);
    R_UNLESS(static_cast<size_t>(result) == dst_size, ResultUnexpectedInCompressedStorageC);
    R_SUCCEED();
}

constexpr DecompressorFunction GetNcaDecompressorFunction(CompressionType type) {
    switch (type) {
    case CompressionType::Lz4:
        return DecompressLz4;
    default:
        return nullptr;
    }
}

} // namespace

const NcaCompressionConfiguration& GetNcaCompressionConfiguration() {
    static const NcaCompressionConfiguration configuration = {
        .get_decompressor = GetNcaDecompressorFunction,
    };

    return configuration;
}

} // namespace FileSys
