# Modules

This code base is currently in the middle of a conversion to use C++20 Named Modules. This document serves as a brief overview of what subsystems, classes, and symbols are exported by what modules.

- [Modules](#modules)
  - [Web Service](#web-service)
  - [Common](#common)
    - [Headers](#headers)
    - [UUID](#uuid)
    - [Types](#types)
    - [Settings](#settings)
    - [Container](#container)
    - [Net](#net)
    - [Thread](#thread)
    - [Compression/ZBIC](#compressionzbic)
    - [Filesystem](#filesystem)
    - [Endian](#endian)
    - [Alignment](#alignment)
    - [Bit](#bit)
    - [SCM](#scm)
    - [Hash](#hash)
    - [Range](#range)
    - [Memory](#memory)
    - [Time](#time)
    - [nvnflinger](#nvnflinger)
    - [Frontend](#frontend)
    - [The Rest](#the-rest)
  - [Network](#network)
  - [Frontend Common](#frontend-common)

## Web Service

`import web_service;`

Exports symbols: `WebService::Client`, `WebService::RoomJson`

## Common

This is split up into several logical targets. Some headers here are excluded from the module conversion due to their heavy reliance on macros.

### Headers

- `common/logging.h` exports logging macros and functions
- `common/assert.h` exports `ASSERT`, `UNREACHABLE` etc
- `common/adpf.h` exports some Android-specific threading utilities
- `common/result.h` exports some HLE result functions and macros
- `common/scope_exit.h` exports scope guard/exit macros

### UUID

`import common.uuid;`

Exports `Common::UUID`.

### Types

`import common.types;`

Exports `uint128` functions, typed addresses (`ProcAddress` et al.), and int type shorthands (`u64` etc).

### Settings

`import common.settings;`

Exports all settings-related functions, enums, and classes.

### Container

`import common.container;`

Exports all sorts of useful containers. See [`src/common/container`](../src/common/container/) for a full list.

### Net

`import common.net;`

Exports `Common::Net::*`, networking utility functions and such.

### Thread

`import common.thread;`

Exports threading/fiber utilities, and threadsafe queue containers.

### Compression/ZBIC

`import common.compression;`
`import common.zbic;`

Exports LZ4 and ZSTD de/compression. `common.zbic` specifically exports ZBIC decompression.

### Filesystem

`import common.fs;`

Exports `Common::FS::*`, all filesystem and file related operations.

### Endian

`import common.endian;`

Exports endian-related functions and classes.

### Alignment

`import common.alignment;`

Exports byte alignment functions (`AlignUp` etc).

### Bit

`import common.bit;`

Exports `Common::BitField` and bit utility functions (`MostSignificantBit` etc).

### SCM

`import common.scm;`

Exports all build identification constants.

### Hash

`import common.hash;`

Exports CityHash, PairHash, and IdentityHash.

### Range

`import common.range;`

Exports range map, range set, and range mutexes.

### Memory

`import common.memory;`

Exports all sorts of memory-related functions and classes. See [`src/common/memory`](../src/common/memory/) for a full list.

### Time

`import common.time;`

Exports `Common::RealTimeClock`, `Common::SteadyClock`, and `Common::TimeZone`.

### nvnflinger

`import common.nvnflinger;`

Exports common `nvnflinger` utilities.

### Frontend

`import common.frontend;`

Exports `EmuWindow`, `FramebufferLayout`, and `GraphicsContext`.

### The Rest

`import common;`

Anything not covered here (e.g. `DynamicLibrary`, `algorithm`, `web_result`) is included in the primary common module.

## Network

`import network;`

Exports symbols:

- `AnnounceMultiplayerRoom::*` (Room, Member, Backend etc)
- `Core::AnnounceMultiplayerSession`
- `Network::{Init,Shutdown,GetRoom,GetRoomMember}`
- `Network::Packet`
- Room/RoomMember utilities and structs
- Network socket/protocol types
- `WebService::WebResult`

## Frontend Common

`import frontend;`

Exports symbols:

- `Config` (abstract base class for ini config files)
- `ContentManager` - Remove DLC/updates/etc, install NSPs/NCAs, verify content etc.
- `FrontendCommon::DataManager` - data directory management, `ReadableBytesSize`
- `FirmwareManager` - key/firmware verification and management
- `FrontendCommon::{GetModFolder,InstallMod}`
- `FrontendCommon::GenerateSettings`
- `UpdateChecker::GetUpdate`
