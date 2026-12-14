// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// Troublesome headers when mixing modules and includes on GCC
// This seems to be a quirk of GCC leaking module fragment definitions? idk

#include <vector>
#include <iterator>
#include <numeric>
#include <functional>
#include <cmath>
#include <cstdlib>
#include <atomic>
#include <memory>
#include <random>
#include <cstring>
#include <format>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stop_token>
#include <thread>
#include <variant>
#include <ranges>
#include <deque>
#include <queue>
#include <filesystem>
#include <algorithm>
#include <map>
#include <set>
#include <typeindex>
#include <initializer_list>
#include <ratio>

#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>
#include <boost/unordered/unordered_map.hpp>

// broken GCC workaround(?)
#if defined(__MINGW32__) && defined(ARCHITECTURE_x86_64)
#include <immintrin.h>
#endif
