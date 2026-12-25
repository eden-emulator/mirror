// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: Copyright 2023 yuzu Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <utility>
#include <vector>

import common.alignment;
import common.types;

namespace VideoCommon {

class UsageTracker {
    // PAGE_SHIFT is a macro on FreeBSD
    static constexpr size_t BUFFER_BYTES_PER_BITSHIFT = 6;
    static constexpr size_t BUFFER_PAGE_SHIFT = 6 + BUFFER_BYTES_PER_BITSHIFT;
    static constexpr size_t BUFFER_PAGE_BYTES = 1 << BUFFER_PAGE_SHIFT;
public:
    explicit UsageTracker(size_t size) {
        const size_t num_pages = (size >> BUFFER_PAGE_SHIFT) + 1;
        pages.resize(num_pages, 0ULL);
        full_ranges.reserve(16);
    }

    void Reset() noexcept {
        std::ranges::fill(pages, 0ULL);
        full_ranges.clear();
    }

    void Track(u64 offset, u64 size) {
        const size_t page = offset >> BUFFER_PAGE_SHIFT;
        const size_t page_end = (offset + size) >> BUFFER_PAGE_SHIFT;
        if (page_end < page || page_end >= pages.size()) {
            return;
        }
        TrackPage(page, offset, size);
        if (page == page_end) {
            return;
        }
        const size_t begin = page + 1;
        if (begin < page_end) {
            // Repeated large bindings already have their interior pages fully marked.
            size_t cursor = begin;
            for (const auto& [r_begin, r_end] : full_ranges) {
                if (r_end <= cursor) {
                    continue;
                }
                if (r_begin >= page_end) {
                    break;
                }
                if (cursor < r_begin) {
                    std::fill(pages.begin() + cursor, pages.begin() + r_begin, ~u64{0});
                }
                cursor = (std::max)(cursor, r_end);
            }
            if (cursor < page_end) {
                std::fill(pages.begin() + cursor, pages.begin() + page_end, ~u64{0});
            }
            InsertAndMergeRange(begin, page_end);
        }
        const size_t offset_end = offset + size;
        const size_t offset_end_page_aligned = Common::AlignDown(offset_end, BUFFER_PAGE_BYTES);
        TrackPage(page_end, offset_end_page_aligned, offset_end - offset_end_page_aligned);
    }

    [[nodiscard]] bool IsUsed(u64 offset, u64 size) const noexcept {
        const size_t page = offset >> BUFFER_PAGE_SHIFT;
        const size_t page_end = (offset + size) >> BUFFER_PAGE_SHIFT;
        if (page_end < page || page_end >= pages.size()) {
            return false;
        }
        if (IsPageUsed(page, offset, size)) {
            return true;
        }
        for (size_t i = page + 1; i < page_end; i++) {
            if (pages[i] != 0) {
                return true;
            }
        }
        const size_t offset_end = offset + size;
        const size_t offset_end_page_aligned = Common::AlignDown(offset_end, BUFFER_PAGE_BYTES);
        return IsPageUsed(page_end, offset_end_page_aligned, offset_end - offset_end_page_aligned);
    }

private:
    void InsertAndMergeRange(size_t begin, size_t end) {
        size_t i = 0;
        const size_t num_ranges = full_ranges.size();
        while (i < num_ranges && full_ranges[i].second < begin) {
            ++i;
        }
        size_t merge_start = i;
        while (i < num_ranges && full_ranges[i].first <= end) {
            begin = (std::min)(begin, full_ranges[i].first);
            end = (std::max)(end, full_ranges[i].second);
            ++i;
        }
        if (i > merge_start) {
            full_ranges[merge_start] = {begin, end};
            if (i > merge_start + 1) {
                full_ranges.erase(full_ranges.begin() + merge_start + 1, full_ranges.begin() + i);
            }
        } else {
            full_ranges.insert(full_ranges.begin() + merge_start, {begin, end});
        }
    }

    void TrackPage(u64 page, u64 offset, u64 size) noexcept {
        const size_t offset_in_page = offset % BUFFER_PAGE_BYTES;
        const size_t first_bit = offset_in_page >> BUFFER_BYTES_PER_BITSHIFT;
        const size_t num_bits = std::min<size_t>(size, BUFFER_PAGE_BYTES) >> BUFFER_BYTES_PER_BITSHIFT;
        const size_t mask = ~u64{0} >> (64 - num_bits);
        pages[page] |= (~u64{0} & mask) << first_bit;
    }

    bool IsPageUsed(u64 page, u64 offset, u64 size) const noexcept {
        const size_t offset_in_page = offset % BUFFER_PAGE_BYTES;
        const size_t first_bit = offset_in_page >> BUFFER_BYTES_PER_BITSHIFT;
        const size_t num_bits = std::min<size_t>(size, BUFFER_PAGE_BYTES) >> BUFFER_BYTES_PER_BITSHIFT;
        const size_t mask = ~u64{0} >> (64 - num_bits);
        const size_t mask2 = (~u64{0} & mask) << first_bit;
        return (pages[page] & mask2) != 0;
    }

private:
    std::vector<u64> pages;
    std::vector<std::pair<size_t, size_t>> full_ranges;
};

} // namespace VideoCommon
