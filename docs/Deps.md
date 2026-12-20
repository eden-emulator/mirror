# Dependencies

To build Eden, you MUST have a C++ compiler. Clang 19+ and GCC 16+ are supported.

- On Linux, this is usually GCC or Clang. Install it through your distribution's package manager.
- On Windows, you have two options:
  - Install [Visual Studio](https://visualstudio.microsoft.com/downloads) and select `Desktop development with C++`. You will need to set your C/C++ compiler to `clang-cl`.
    - The default MSVC frontend is entirely unsupported.
    - You will need to install LLVM/Clang **23+** from its [releases page](https://github.com/llvm/llvm-project/releases).
  - Install [MSYS2](https://msys2.org) and use Clang or GCC. UCRT64 and CLANGARM64 are the only two supported environments for now.
- On macOS, you must use [Homebrew](https://brew.sh)'s Clang (`brew install llvm`).
  - The default Apple Clang (`xcode-select --install`) is currently incompatible.
  - This is because Apple Clang does not currently support C++20 modules (specifically, it lacks `clang-scan-deps`). It's currently unknown when/if it will ever support modules, so for now stick to Homebrew.
  - Intel Macs are not supported.

The following additional tools are also required:

- **[CMake](https://www.cmake.org/)** 3.31+
  - **[Ninja](https://ninja-build.org/)** 1.11+ is also required
- **[Git](https://git-scm.com/)** for version control
  - **[Windows installer](https://gitforwindows.org)**
- On Windows, you must install the **[Vulkan SDK](https://vulkan.lunarg.com/sdk/home#windows)** as well
  - *A convenience script to install the latest SDK is provided in:*
    - `tools/windows/install-vulkan-sdk.ps1` (for PowerShell 5+)
    - `tools/windows/install-vulkan-sdk.sh` (for Git Bash, etc)

If building the Qt frontend:

- CMake must be >=4.5.0.
- Qt must be installed on the system, or `YUZU_USE_BUNDLED_QT=ON` must be set.
  - Linux, BSD, macOS, and MSYS2 can install this through the package manager.
  - MSVC will always have a bundled Qt available, but if you wish to use a system Qt, use the official [Qt Installer](https://www.qt.io/download-qt-installer-oss).

If you're using `clang-cl`:

- For Qt Creator, ensure the generator is set to Ninja, and your selected kit uses clang-cl.
- Or from the command line: `cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_C_COMPILER=clang-cl`

If you are on **Windows** and building with **MSVC** or **clang-cl**, you may go [back home](Build.md) and continue.

## Externals

All dependencies will use system packages if available, but will otherwise be fetched and built by CPMUtil.

- [FFmpeg](https://ffmpeg.org/)
  - You will also need [nasm](https://www.nasm.us/) if building from source.
- [SDL3](https://www.libsdl.org/) 3.2.10+
- [OpenSSL](https://www.openssl.org/source/) 4.0+
- [Boost](https://www.boost.org/users/download/) 1.87.0+
- [Catch2](https://github.com/catchorg/Catch2) 3.0.1 if `YUZU_TESTS` or `DYNARMIC_TESTS` are on
- [lz4](http://www.lz4.org)
- [ZLIB](https://www.zlib.net/) 1.2+
- [zstd](https://facebook.github.io/zstd/) 1.5+
- [enet](http://enet.bespin.org/) 1.3+
- [Opus](https://opus-codec.org/) 1.3+
- [Jacinth](https://github.com/crueter/jacinth) 0.1.0+
- [Hydrocarbon](https://github.com/crueter/hydrocarbon) 0.1.1+
- [SimpleIni](https://github.com/brofield/simpleini)
- [DiscordRPC](https://github.com/eden-emulator/discord-rpc)
- [cubeb](https://github.com/mozilla/cubeb)
- [libusb](https://github.com/libusb/libusb)
- [VulkanMemoryAllocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator)
- [sirit](https://github.com/eden-emulator/sirit)
- [glslang](https://github.com/khronosGroup/glslang)

If Qt is enabled:

- [QuaZip](https://github.com/stachenov/quazip) 1.3+

Vulkan 1.4.317+ is also needed:

- [VulkanUtilityLibraries](https://github.com/KhronosGroup/Vulkan-Utility-Libraries)
- [VulkanHeaders](https://github.com/KhronosGroup/Vulkan-Headers)
- [SPIRV-Headers](https://github.com/KhronosGroup/SPIRV-Headers)

On amd64:

- [xbyak](https://github.com/herumi/xbyak)

On aarch64 OR if `DYNARMIC_TESTS` is on:

- [oaknut](https://github.com/merryhime/oaknut) 2.0.1+

On riscv64:

- [biscuit](https://github.com/lioncash/biscuit) 0.9.1+

On loongarch64:

- [lagoon](http://github.com/loongson-community/lagoon)

## Commands

These are commands to install all necessary dependencies on various Linux and BSD distributions, as well as macOS. Always review what you're running before you hit Enter!

Notes for writers: Include build tools as well, assume user has NOTHING installed (i.e a fresh install) but that they have updated beforehand so no `upgrade && update` or equivalent should be mentioned - except for rolling release systems like Arch.

Click on the arrows to expand.

<details>
<summary>Gentoo Linux</summary>

GURU must be enabled:

```sh
sudo emerge -a app-eselect/eselect-repository
sudo eselect repository enable guru
sudo emaint sync -r guru
```

Now, install all deps:

```sh
sudo emerge -a \
    app-arch/lz4 app-arch/zstd app-arch/unzip \
    dev-libs/libusb dev-libs/sirit \
    dev-libs/boost dev-libs/openssl dev-libs/discord-rpc \
    dev-util/spirv-headers dev-util/vulkan-headers \
    dev-util/vulkan-utility-libraries dev-util/glslang \
    media-gfx/renderdoc media-libs/libva media-libs/opus media-video/ffmpeg \
    media-libs/VulkanMemoryAllocator media-libs/libsdl3 media-libs/cubeb \
    net-libs/enet \
    sys-libs/zlib \
    dev-cpp/simpleini dev-cpp/jacinth dev-cpp/hydrocarbon \
    games-util/gamemode \
    net-wireless/wireless-tools \
    dev-qt/qtbase:6 dev-qt/qtcharts:6 dev-libs/quazip \
    virtual/pkgconfig
```

- On `amd64`, also add `dev-libs/xbyak`
- On `riscv64`, also add `dev-libs/biscuit` (currently unavailable)
- On `aarch64`, also add `dev-libs/oaknut`
- If tests are enabled, also add `dev-libs/oaknut` and `dev-cpp/catch`

Required USE flags:

- `dev-qt/qtbase network concurrent dbus gui widgets`
- `media-libs/libsdl3 haptic joystick sound video`
  - Adding `X vulkan udev opengl` is recommended but not required

[Caveats](./Caveats.md#gentoo-linux)

</details>

<details>
<summary>Arch Linux</summary>

```sh
sudo pacman -Syu --needed base-devel boost catch2 cmake enet ffmpeg git glslang lz4 ninja openssl opus qt6-base qt6-multimedia qt6-charts sdl3 zlib zstd zip unzip vulkan-headers vulkan-utility-libraries libusb spirv-headers
```

- Building with QT Web Engine requires `qt6-webengine` as well.
- Proper Wayland support requires `qt6-wayland`
- GCC 16 or later is required.

</details>

<details>
<summary>Ubuntu Derivatives</summary>

```sh
sudo apt-get install autoconf cmake g++-16 gcc-16 git glslang-tools libglu1-mesa-dev libhidapi-dev libpulse-dev libtool libudev-dev libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 libxcb-xinerama0 libxcb-xkb1 libxext-dev libxkbcommon-x11-0 mesa-common-dev nasm ninja-build qt6-base-private-dev catch2 liblz4-dev libzstd-dev libssl-dev libavfilter-dev libavcodec-dev libswscale-dev pkg-config zlib1g-dev libva-dev libvdpau-dev qt6-tools-dev qt6-charts-dev libvulkan-dev spirv-headers libusb-1.0-0-dev libxbyak-dev libboost-dev libboost-fiber-dev libboost-context-dev libsdl3-dev libopus-dev libasound2t64 vulkan-utility-libraries-dev
```

Ubuntu 26.10 or later is required. Debian and Mint are unsupported until they get GCC 16 and CMake 4.5.0.

</details>

<details>
<summary>Fedora</summary>

```sh
sudo dnf install autoconf cmake gcc{,-c++} glslang hidapi-devel json-devel libtool libusb1-devel libzstd-devel lz4-devel nasm ninja-build openssl-devel pulseaudio-libs-devel qt6-linguist qt6-qtbase{-private,}-devel qt6-qtwebengine-devel qt6-qtmultimedia-devel qt6-charts-devel speexdsp-devel wayland-devel zlib-devel ffmpeg-devel libXext-devel boost jq
```

Fedora 44 or later is required.

</details>

<details>
<summary>Alpine</summary>

This is currently unsupported until GCC 16 is added.

First, enable the community repository; [see here](https://wiki.alpinelinux.org/wiki/Repositories#Enabling_the_community_repository).

```sh
# Enable the community repository
setup-apkrepos -c

# Install
apk add g++ git cmake make mesa-dev qt6-qtbase-dev qt6-qtbase-private-dev libquazip1-qt6 ffmpeg-dev qt6-charts-dev libusb-dev libtool boost-dev sdl3-dev zstd-dev vulkan-utility-libraries openssl-dev lz4-dev opus-dev jq patch glslang
```

</details>
<details>
<summary>Void Linux</summary>

```sh
xbps-install -Su git make cmake clang pkg-config patch SPIRV-Headers lz4 liblz4-devel boost-devel ffmpeg6-devel catch2 Vulkan-Utility-Libraries Vulkan-Headers glslang openssl-devel SDL3-devel quazip-qt6-devel qt6-base-devel qt6-charts-devel libenet-devel libusb-devel
```

</details>

<details>
<summary>NixOS</summary>

A convenience script is provided on the root of this project [shell.nix](../shell.nix). Run the usual `nix-shell`.

If you're going for a pure build (i.e no downloaded deps), use `-DYUZU_USE_CPM=ON -DCPMUTIL_FORCE_SYSTEM=ON`.

</details>

<details>
<summary>macOS</summary>

Install dependencies from **[Homebrew](https://brew.sh/)**

```sh
brew install autoconf automake boost ffmpeg glslang hidapi libtool libusb lz4 ninja openssl pkg-config qt@6 sdl3 speexdsp zlib zstd cmake Catch2 molten-vk vulkan-loader llvm lld
```

[Caveats](./Caveats.md#macos).

</details>

<details>
<summary>FreeBSD</summary>

FreeBSD is currently unsupported due to lacking CMake 4.5.0. You can still build without the Qt frontend, however.

As root run:

```sh
pkg install devel/cmake devel/sdl3 devel/boost-libs devel/catch2 devel/ninja devel/nasm devel/autoconf devel/pkgconf devel/qt6-base x11-toolkits/qt6-charts devel/simpleini net/enet multimedia/ffnvcodec-headers multimedia/ffmpeg audio/opus archivers/liblz4 lang/gcc16 graphics/glslang graphics/vulkan-utility-libraries graphics/vulkan-utility-libraries graphics/vulkan-headers graphics/spirv-headers quazip-qt6
```

FreeBSD 15.2 or later is required.

[Caveats](./Caveats.md#freebsd).

</details>

<details>
<summary>MSYS2</summary>

- Open the `MSYS2 UCRT64` shell on AMD/Intel, or `MSYS2 CLANGARM64` on ARM
- Download and install all dependencies:

```sh
pacman -Syu
pacman -S --needed git make autoconf libtool automake-wrapper jq patch pactoys
pacboy -S --needed qt6-base qt6-charts qt6-tools qt6-translations qt6-svg cmake toolchain clang vulkan-memory-allocator vulkan-devel glslang boost lz4 zlib zstd enet opus libusb openssl SDL3 ffmpeg
```

Notes:

- You can omit `qt6` entirely and choose to enable `-DYUZU_USE_BUNDLED_QT=ON`.
  - If you do this, you can also safely omit `ffmpeg`, `openssl`, and `SDL3`.
- Add `qt-creator` to the `MINGW` variable to install Qt Creator. You can then create a Start Menu shortcut to the MinGW Qt Creator by running `powershell "\$s=(New-Object -COM WScript.Shell).CreateShortcut('C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Qt Creator.lnk');\$s.TargetPath='C:\\msys64\\mingw64\\bin\\qtcreator.exe';\$s.Save()"` in Git Bash or MSYS2.

[Caveats](./Caveats.md#msys2).

</details>
<details>

## All Done

You may now return to the **[root build guide](Build.md)**.
