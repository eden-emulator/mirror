// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>

#include <catch2/catch_test_macros.hpp>

#include "core/hle/service/nfc/common/amiibo_crypto.h"

import common.fs;

namespace AmiiboCrypto = Service::NFP::AmiiboCrypto;

namespace {

// Made-up keys, only their layout is real
void WriteTestKeys(const std::filesystem::path& dir) {
    std::array<AmiiboCrypto::InternalKey, 2> keys{};
    u8 next = 1;
    for (auto& key : keys) {
        for (auto& byte : key.hmac_key) {
            byte = next++;
        }
        std::memcpy(key.type_string.data(), "made-up infos", 14);
        key.magic_length = 14;
        for (auto& byte : key.magic_bytes) {
            byte = next++;
        }
        for (auto& byte : key.xor_pad) {
            byte = next++;
        }
    }
    std::ofstream file{dir / "key_retail.bin", std::ios::binary};
    file.write(reinterpret_cast<const char*>(keys.data()), sizeof(keys));
}

} // Anonymous namespace

TEST_CASE("AmiiboCrypto: Every amiibo version survives a save", "[core]") {
    const auto dir = std::filesystem::temp_directory_path() / "eden-amiibo-test";
    std::filesystem::create_directories(dir);
    WriteTestKeys(dir);
    const auto old_dir = Common::FS::GetEdenPath(Common::FS::EdenPath::KeysDir);
    Common::FS::SetEdenPath(Common::FS::EdenPath::KeysDir, dir);

    std::array<bool, 4> decoded{};
    std::array<u8, 4> versions{};
    for (u8 version = 0; version < 4; ++version) {
        Service::NFP::NTAG215File tag{};
        tag.write_counter = 7;
        tag.amiibo_version = version;
        tag.keygen_salt[3] = 0x5a;
        Service::NFP::EncryptedNTAG215File encrypted{};
        REQUIRE(AmiiboCrypto::EncodeAmiibo(tag, encrypted));
        Service::NFP::NTAG215File result{};
        decoded[version] = AmiiboCrypto::DecodeAmiibo(encrypted, result);
        versions[version] = result.amiibo_version;
    }

    Common::FS::SetEdenPath(Common::FS::EdenPath::KeysDir, old_dir);
    std::filesystem::remove_all(dir);

    REQUIRE(decoded == std::array{true, true, true, true});
    REQUIRE(versions == std::array<u8, 4>{0, 1, 2, 3});
}
