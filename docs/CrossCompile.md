# Cross compiling

General guide for cross compiling.

## Gentoo

Gentoo's cross-compilation setup is relatively easy, provided you're already familiar with portage. A [cross toolchain file](../CMakeModules/toolchains/GentooCross.cmake) is provided. Throughout this section, replace `aarch64` with whatever target architecture you desire.

### Crossdev

First, emerge crossdev via `sudo emerge -a sys-devel/crossdev`.

Now, set up the environment depending on the target architecture; e.g.

```sh
sudo crossdev aarch64
```

### QEMU

If you don't have a host Gentoo system of your target architecture, you should install a QEMU user setup for testing. To do so, enable the relevant USE flags for `app-emulation/qemu`:

```txt
app-emulation/qemu static-user qemu_user_targets_aarch64
```

To use cross-emerged shared libraries, you will also need to tell qemu where the sysroot is. You can do this with an alias:

```sh
alias qemu-aarch64="qemu-aarch64 -L /usr/aarch64-unknown-linux-gnu"
```

### Dependencies

Dependencies are the same [as normal Gentoo](./Deps.md#Commands); simply replace the `emerge` command with `emerge-<target>-unknown-linux-gnu` (e.g. `emerge-aarch64-unknown-linux-gnu`). However, there are a few caveats:

#### Enabling GURU

Since Crossdev sysroots are effectively isolated from the system w.r.t. Portage, you must manually enable GURU in your sysroot. Run the following as root:

```sh
mkdir -p /usr/aarch64-unknown-linux-gnu/etc/portage/repos.conf
cat << EOF > /usr/aarch64-unknown-linux-gnu/etc/portage/repos.conf/guru.conf
[guru]
location = /var/db/repos/guru
auto-sync = no
priority = 1
EOF
```

#### Package Errata

Crossdev is not perfect, and you may face some challenges with packages that are not properly keyworded or have issues on specific architectures. These behaviors are, unfortunately, not well documented, and certain build systems such as Meson--and certain troublesome packages like GTK--are generally unfriendly towards cross-compilation.

Thus, it may be desirable to emerge a minimal set of dependencies and allow Eden's build system to handle the rest for you. At a minimum, you *only* need standard system libraries (Crossdev does this for you), Qt, libdrm, and libva:

```sh
sudo emerge-aarch64-unknown-linux-gnu dev-qt/qtbase:6 dev-qt/qtcharts:6 media-libs/libva x11-libs/libdrm
```

You may also need some X11 libraries.

From here, CPMUtil will take care of everything else. For extra insurance, you may want to set `-DCPMUTIL_FORCE_BUNDLED=ON` in your configure command.

### Building

From here, building is relatively standard. The [cross toolchain file](../CMakeModules/toolchains/GentooCross.cmake) contains a few additional configurations, but generally all you need to do is set `CROSS_TARGET` and `CMAKE_TOOLCHAIN_FILE`. Disabling OpenGL is strongly recommended as well.

```sh
cmake -S . -B build/aarch64 -DCMAKE_TOOLCHAIN_FILE=CMakeModules/toolchains/GentooCross.cmake -GNinja -DCROSS_TARGET=aarch64 -DENABLE_OPENGL=OFF
```

With that done, you can build as normal:

```sh
cmake --build build/aarch64
```

And finally, run the compiled executable with QEMU!

```sh
qemu-aarch64 build/aarch64/bin/eden
```

## Windows from Linux

You can compile Eden for Windows from a Linux host in one of two ways.

### MinGW

This compiles Eden in the same way that our native Windows MinGW builds are made.

First off, you *must* have a host Qt installed. If you want localization, install Qt Tools as well. Take note of where it's located; usually this will be `/usr/lib/qt`, or `/usr/lib64/qt6`, or something along those lines.

Next, you need to set up a MinGW toolchain that both targets the UCRT and has POSIX threads enabled. The way to do this depends on the distribution.

<details>
<summary>Arch Linux</summary>

`sudo pacman -S mingw-w64`

This is packaged with POSIX threads and UCRT already as the default.

</details>

<details>
<summary>Fedora Linux</summary>

`sudo dnf install ucrt64-gcc-c++ ucrt64-winpthreads`

This is packaged with POSIX threads and UCRT. The target triple is `x86_64-w64-mingw32ucrt` instead of `x86_64-w64-mingw32`.

</details>

<details>
<summary>Gentoo Linux</summary>

POSIX threads and the UCRT are not enabled by default. You must bootstrap first, then enable UCRT, extra libraries, and POSIX threads, then re-emerge. Run as root:

```sh
crossdev --target x86_64-w64-mingw32

# enable UCRT and winpthreads lib
sed -i 's/-libraries/default-ucrt libraries/' /etc/portage/package.use/cross-x86_64-w64-mingw32

# enable POSIX threads
echo 'EXTRA_ECONF="--enable-threads=posix"' > /etc/portage/env/mingw-posix.conf
echo 'cross-x86_64-w64-mingw32/gcc mingw-posix.conf' >> /etc/portage/package.env/cross-x86_64-w64-mingw32

# rebuild runtime and GCC
emerge --oneshot cross-x86_64-w64-mingw32/mingw64-runtime cross-x86_64-w64-mingw32/gcc
```

</details>

After installing your toolchain, verify that it targets the UCRT and POSIX threads (replace `mingw32` with `mingw32ucrt` on Debian/Fedora):

```sh
# check UCRT
$ echo '#include <stdio.h>
#ifndef _UCRT
#error UCRT is not enabled
#endif' | x86_64-w64-mingw32-gcc -c -x c -o /dev/null - && echo "UCRT is enabled"
UCRT is enabled

# check POSIX threads
$ x86_64-w64-mingw32-gcc -v 2>&1 | grep "Thread model"
Thread model: posix
```

<!-- TODO: Gentoo aarch64 -->

Finally, configure:

```sh
cmake -S . -B build/mingw --toolchain CMakeModules/toolchains/MinGWCross.cmake \
    -GNinja -DQT_HOST_PATH=/usr/lib64/qt6 -DYUZU_USE_BUNDLED_QT=ON -DCMAKE_BUILD_TYPE=Release
```

- `QT_HOST_PATH` is the host installation of Qt 6 you noted earlier.
- This can be a bit slow during incremental builds, so `-DUSE_CCACHE=ON` is recommended.
- `-DYUZU_USE_BUNDLED_QT=ON` *can* be omitted in theory, but in practice, most distributions' MinGW builds are totally broken and not worth bothering with. You're best off just using all bundled dependencies to make your life easier.

From there, build as normal:

```sh
cmake --build build/mingw
```

### clang-cl (MSVC)

This compiles Eden in the same way that our native Windows MSVC builds are made.

First off, you *must* have a host Qt installed. If you want localization, install Qt Tools as well. Take note of where it's located; usually this will be `/usr/lib/qt`, or `/usr/lib64/qt6`, or something along those lines. You will also need a Clang 21+ build with `clang-cl` support included. Most distributions will have this by default.

Finally, set up an xwin root. You can set this up wherever; automated setup may come in the future. Download the latest [xwin](https://github.com/Jake-Shadle/xwin/releases/latest) for your architecture, then run:

```sh
/path/to/xwin --accept-license --arch x86_64 --manifest-version 18 \
  splat --preserve-ms-arch-notation --include-debug-libs --output xwin
```

A good place to put this would be in Eden's `.cache` directory.

Once all of those are setup, configure:

```sh
cmake -S . -B build/msvc -DXWIN_PATH=$PWD/.cache/xwin --toolchain CMakeModules/toolchains/MSVCCrossAMD64.cmake \
    -GNinja -DQT_HOST_PATH=/usr/lib64/qt6 -DCMAKE_BUILD_TYPE=Release
```

- `XWIN_PATH` is wherever you put the xwin splat.
- `QT_HOST_PATH` is the host installation of Qt 6 you noted earlier.
- This can be a bit slow during incremental builds, so `-DUSE_CCACHE=ON` is recommended.

From there, just build as normal:

```sh
cmake --build build/msvc
```

Your Windows executables will then be in `build/msvc/bin`. You can run these through WINE or transfer them to a Windows PC.

#### ARM

You can do the same with an ARM target:

```sh
/path/to/xwin --accept-license --arch aarch64 --manifest-version 18 \
  splat --preserve-ms-arch-notation --include-debug-libs --output xwin

cmake -S . -B build/msvc-arm -DXWIN_PATH=$PWD/.cache/xwin --toolchain CMakeModules/toolchains/MSVCCrossARM64.cmake \
    -GNinja -DQT_HOST_PATH=/usr/lib64/qt6 -DCMAKE_BUILD_TYPE=Release

cmake --build build/msvc-arm
```

## macOS from Linux

This compiles Eden in the same way that our native macOS Clang builds are made.

First off, you *must* have a host Qt installed. If you want localization, install Qt Tools as well. Take note of where it's located; usually this will be `/usr/lib/qt`, or `/usr/lib64/qt6`, or something along those lines. You will also need a Clang 21+ build with Darwin support included. Most distributions will have this by default.

Then, you will need to install `mig` (Mach-O Interface Generator):

```sh
git clone --branch=cross_platform https://github.com/markmentovai/bootstrap_cmds
cd bootstrap_cmds
autoreconf --install
sh configure
make
sudo make install
```

Finally, you will need to set up a Mac OS SDK. You can set this up wherever; automated setup may come in the future. Download the latest [xmac](https://github.com/Jarred-Sumner/xmac), or any other command-line tool to download the MacOS SDK, then create a splat:

```sh
curl -fsSL https://github.com/jarred-sumner/xmac/releases/latest/download/xmac-linux-x64 -o xmac
chmod +x xmac
./xmac splat --accept-license
```

A good place to put this would be in Eden's `.cache` directory.

Once all of those are setup, configure:

```sh
cmake -S . -B build/macos -DXMAC_PATH=$PWD/.cache/xmac-sdk --toolchain CMakeModules/toolchains/MacOSCross.cmake \
    -GNinja -DQT_HOST_PATH=/usr/lib64/qt6 -DCMAKE_BUILD_TYPE=Release
```

- `XMAC_PATH` is wherever you put the xwin splat.
- `QT_HOST_PATH` is the host installation of Qt 6 you noted earlier.
- This can be a bit slow during incremental builds, so `-DUSE_CCACHE=ON` is recommended.

From there, just build as normal:

```sh
cmake --build build/macos
```

Your macOS app package will then be in `build/macos/bin`. You can then transfer this to your Mac and run it as normal.
