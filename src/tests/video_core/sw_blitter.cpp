// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <bit>
#include <cstring>
#include <limits>
#include <span>

#include <catch2/catch_test_macros.hpp>

#include "video_core/engines/sw_blitter/converter.h"
#include "video_core/gpu.h"

namespace {

using Tegra::RenderTargetFormat;
using Color = std::array<f32, 4>;

template <typename T>
Color Read(RenderTargetFormat format, T value) {
    Tegra::Engines::Blitter::ConverterFactory factory;
    std::array<u8, sizeof(T)> bytes;
    std::memcpy(bytes.data(), &value, sizeof(T));
    Color color{};
    factory.GetFormatConverter(format)->ConvertTo(bytes, color);
    return color;
}

template <typename T>
T Write(RenderTargetFormat format, const Color& color) {
    Tegra::Engines::Blitter::ConverterFactory factory;
    std::array<u8, sizeof(T)> bytes{};
    factory.GetFormatConverter(format)->ConvertFrom(color, bytes);
    T value;
    std::memcpy(&value, bytes.data(), sizeof(T));
    return value;
}

constexpr Color RED{1.0f, 0.0f, 0.0f, 0.0f};
constexpr Color BLUE{0.0f, 0.0f, 1.0f, 0.0f};
constexpr Color ALPHA{0.0f, 0.0f, 0.0f, 1.0f};

} // Anonymous namespace

TEST_CASE("SwBlitter: Packed formats place their components", "[video_core]") {
    REQUIRE(Write<u32>(RenderTargetFormat::A8B8G8R8_UNORM, RED) == 0x000000ffU);
    REQUIRE(Write<u32>(RenderTargetFormat::A8B8G8R8_UNORM, ALPHA) == 0xff000000U);
    REQUIRE(Write<u32>(RenderTargetFormat::A8R8G8B8_UNORM, RED) == 0x00ff0000U);
    REQUIRE(Write<u32>(RenderTargetFormat::A8R8G8B8_UNORM, BLUE) == 0x000000ffU);
    REQUIRE(Write<u32>(RenderTargetFormat::A2B10G10R10_UNORM, RED) == 0x000003ffU);
    REQUIRE(Write<u32>(RenderTargetFormat::A2B10G10R10_UNORM, ALPHA) == 0xc0000000U);
    REQUIRE(Write<u16>(RenderTargetFormat::R5G6B5_UNORM, RED) == 0xf800U);
    REQUIRE(Write<u16>(RenderTargetFormat::R5G6B5_UNORM, BLUE) == 0x001fU);
    REQUIRE(Write<u16>(RenderTargetFormat::A1R5G5B5_UNORM, ALPHA) == 0x8000U);
    REQUIRE(Write<u16>(RenderTargetFormat::A1R5G5B5_UNORM, RED) == 0x7c00U);
}

TEST_CASE("SwBlitter: Packed formats read their components", "[video_core]") {
    REQUIRE(Read<u32>(RenderTargetFormat::A8B8G8R8_UNORM, 0x000000ffU) == RED);
    REQUIRE(Read<u32>(RenderTargetFormat::A8R8G8B8_UNORM, 0x000000ffU) == BLUE);
    REQUIRE(Read<u32>(RenderTargetFormat::A2B10G10R10_UNORM, 0xc0000000U) == ALPHA);
    REQUIRE(Read<u16>(RenderTargetFormat::A1R5G5B5_UNORM, 0x8000U) == ALPHA);
    // A missing alpha is one
    REQUIRE(Read<u16>(RenderTargetFormat::R5G6B5_UNORM, 0xf800U) == Color{1.0f, 0.0f, 0.0f, 1.0f});
    REQUIRE(Read<u32>(RenderTargetFormat::X8R8G8B8_UNORM, 0x000000ffU) ==
            Color{0.0f, 0.0f, 1.0f, 1.0f});
    REQUIRE(Read<u32>(RenderTargetFormat::X8B8G8R8_SRGB, 0x000000ffU) ==
            Color{1.0f, 0.0f, 0.0f, 1.0f});
    REQUIRE(Read<u8>(RenderTargetFormat::R8_UNORM, 0xffU) == Color{1.0f, 0.0f, 0.0f, 1.0f});
}

TEST_CASE("SwBlitter: Half floats", "[video_core]") {
    const auto encode = [](f32 value) {
        return Write<u16>(RenderTargetFormat::R16_FLOAT, Color{value});
    };
    const auto decode = [](u16 value) {
        return Read<u16>(RenderTargetFormat::R16_FLOAT, value)[0];
    };
    constexpr f32 INF = std::numeric_limits<f32>::infinity();
    REQUIRE(encode(0.0f) == 0x0000U);
    REQUIRE(encode(-0.0f) == 0x8000U);
    REQUIRE(encode(1.0f) == 0x3c00U);
    REQUIRE(encode(-2.0f) == 0xc000U);
    REQUIRE(encode(65504.0f) == 0x7bffU);
    REQUIRE(encode(65520.0f) == 0x7c00U);
    REQUIRE(encode(1.0e9f) == 0x7c00U);
    REQUIRE(encode(-INF) == 0xfc00U);
    REQUIRE(encode(0x1.0p-24f) == 0x0001U);
    REQUIRE(encode(0x1.0p-25f) == 0x0000U);
    REQUIRE(encode(0x1.8p-25f) == 0x0001U);
    // Every half that is not a NaN survives a round trip
    for (u32 half = 0; half <= 0xffffU; ++half) {
        if ((half & 0x7c00U) == 0x7c00U && (half & 0x3ffU) != 0) {
            continue;
        }
        if (encode(decode(static_cast<u16>(half))) != half) {
            FAIL("half " << half);
        }
    }
    REQUIRE(decode(0x3e00U) == 1.5f);
    REQUIRE(decode(0x0001U) == 0x1.0p-24f);
}

TEST_CASE("SwBlitter: B10G11R11 floats", "[video_core]") {
    constexpr auto FORMAT = RenderTargetFormat::B10G11R11_FLOAT;
    REQUIRE(Write<u32>(FORMAT, RED) == 0x000003c0U);
    REQUIRE(Write<u32>(FORMAT, BLUE) == 0x78000000U);
    REQUIRE(Write<u32>(FORMAT, Color{-1.0f, 0.0f, 0.0f, 0.0f}) == 0U);
    REQUIRE(Read<u32>(FORMAT, 0x780003c0U) == Color{1.0f, 0.0f, 1.0f, 1.0f});
}
