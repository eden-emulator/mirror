// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2019 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <optional>

#include "common/assert.h"

module common.memory;

import common.types;

import :host_memory;
import :page_table;

namespace Common {

PageTable::PageTable() = default;

PageTable::~PageTable() noexcept = default;

void PageTable::Resize(std::size_t address_space_width_in_bits, std::size_t page_bits) {
    ASSERT(page_bits < address_space_width_in_bits && address_space_width_in_bits < 64);
    auto const num_page_table_entries = 1ULL << (address_space_width_in_bits - page_bits);
    if (entries.size() != 0) {
        entries.ZeroRegion(0, entries.size());
    }
    entries.ResizeAndClear(num_page_table_entries);
    if (permissions.size() != 0) {
        permissions.ZeroRegion(0, permissions.size());
    }
    permissions.ResizeAndClear(num_page_table_entries);
    current_address_space_width_in_bits = address_space_width_in_bits;
    current_page_bits = page_bits;
}

void PageTable::SetMemoryPermission(u64 address, u64 size, MemoryPermission permission) {
    const u64 first = address >> current_page_bits;
    const u64 end = first + (size >> current_page_bits);
    ASSERT(end <= permissions.size());
    permissions.CommitRegion(first, end);
    for (u64 page = first; page < end; ++page) {
        permissions.GetUnchecked(page).store(static_cast<u8>(permission),
                                             std::memory_order_release);
    }
}

MemoryPermission PageTable::GetMemoryPermission(u64 address) const {
    return static_cast<MemoryPermission>(
        permissions[address >> current_page_bits].load(std::memory_order_acquire));
}

std::optional<MemoryAccessFault> PageTable::GetMemoryAccessFault(
    u64 address, u64 size, MemoryPermission permission) const {
    if (size == 0) {
        return std::nullopt;
    }
    const u64 limit = u64{1} << current_address_space_width_in_bits;
    if (address >= limit) {
        return MemoryAccessFault{address, false};
    }
    const u64 page_size = u64{1} << current_page_bits;
    u64 remaining = (std::min)(size, limit - address);
    const bool out_of_range = remaining != size;
    while (remaining != 0) {
        const u64 page = address >> current_page_bits;
        if ((GetMemoryPermission(address) & permission) != permission) {
            return MemoryAccessFault{address, entries[page].Type() != PageType::Unmapped};
        }
        const u64 amount = (std::min)(remaining, page_size - (address & (page_size - 1)));
        address += amount;
        remaining -= amount;
    }
    return out_of_range ? std::optional{MemoryAccessFault{limit, false}} : std::nullopt;
}

} // namespace Common
