// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-FileCopyrightText: 2024 yuzu Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

module;

#include <functional>
#include <memory>

export module common.range:range_sets;

import common.types;

export namespace Common {

template <typename AddressType>
class RangeSet {
public:
    RangeSet();
    ~RangeSet();

    RangeSet(RangeSet const&) = delete;
    RangeSet& operator=(RangeSet const&) = delete;

    RangeSet(RangeSet&& other);
    RangeSet& operator=(RangeSet&& other);

    void Add(AddressType base_address, size_t size);
    void Subtract(AddressType base_address, size_t size);
    void Clear();
    bool Empty() const;

    template <typename Func>
    void ForEach(Func&& func) const {
        ForEachImpl(std::ref(func));
    }

    template <typename Func>
    void ForEachInRange(AddressType base_address, size_t size, Func&& func) const {
        ForEachInRangeImpl(base_address, size, std::ref(func));
    }

private:
    using VisitCallback = std::function<void(const AddressType&, const AddressType&)>;
    using RangeCallback = std::function<void(AddressType&, AddressType&)>;

    void ForEachImpl(const VisitCallback& func) const;
    void ForEachInRangeImpl(AddressType base_address, size_t size, const RangeCallback& func) const;

    struct RangeSetImpl;
    std::unique_ptr<RangeSetImpl> m_impl;
};

template <typename AddressType>
class OverlapRangeSet {
public:
    OverlapRangeSet();
    ~OverlapRangeSet();

    OverlapRangeSet(OverlapRangeSet const&) = delete;
    OverlapRangeSet& operator=(OverlapRangeSet const&) = delete;

    OverlapRangeSet(OverlapRangeSet&& other);
    OverlapRangeSet& operator=(OverlapRangeSet&& other);

    void Add(AddressType base_address, size_t size);
    void Subtract(AddressType base_address, size_t size);

    template <typename Func>
    void Subtract(AddressType base_address, size_t size, Func&& on_delete) {
        SubtractImpl(base_address, size, std::ref(on_delete));
    }

    void DeleteAll(AddressType base_address, size_t size);
    void Clear();
    bool Empty() const;

    template <typename Func>
    void ForEach(Func&& func) const {
        ForEachImpl(std::ref(func));
    }

    template <typename Func>
    void ForEachInRange(AddressType base_address, size_t size, Func&& func) const {
        ForEachInRangeImpl(base_address, size, std::ref(func));
    }

private:
    using DeleteCallback = std::function<void(AddressType, AddressType)>;
    using VisitCallback = std::function<void(const AddressType&, const AddressType&, const s32&)>;
    using RangeCallback = std::function<void(AddressType&, AddressType&, const s32&)>;

    void SubtractImpl(AddressType base_address, size_t size, const DeleteCallback& on_delete);
    void ForEachImpl(const VisitCallback& func) const;
    void ForEachInRangeImpl(AddressType base_address, size_t size, const RangeCallback& func) const;

    struct OverlapRangeSetImpl;
    std::unique_ptr<OverlapRangeSetImpl> m_impl;
};

} // namespace Common
