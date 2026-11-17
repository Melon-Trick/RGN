// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "session.h"
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace rgn_c {
template <class T>
bool readable(const T* value, std::size_t count) noexcept {
    return (!count || value) && count <= std::numeric_limits<std::ptrdiff_t>::max() / sizeof(T);
}

template <class Item, class Report>
bool disjointOutputs(Item* items, std::size_t capacity, Report* report) noexcept {
    if (!report || !readable(items, capacity))
        return false;
    if (!capacity)
        return true;
    // O(1) time and stack on the installed flat-address ABIs. readable()
    // bounds the item byte count. Comparing distances avoids forming end
    // pointers or overflowing an address. Storage validity belongs to the caller.
    const auto itemsAddress = reinterpret_cast<std::uintptr_t>(items);
    const auto reportAddress = reinterpret_cast<std::uintptr_t>(report);
    return itemsAddress <= reportAddress ? reportAddress - itemsAddress >= capacity * sizeof(Item)
                                         : itemsAddress - reportAddress >= sizeof(Report);
}

inline std::string_view keyView(RgnSessionKey value) {
    if (!value.length)
        return {};
    if (!readable(value.bytes, value.length))
        throw std::invalid_argument("Invalid key storage");
    return {value.bytes, value.length};
}
} // namespace rgn_c
