// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "session.h"
#include <limits>
#include <stdexcept>
#include <string_view>

namespace rgn_c {
template <class T>
bool readable(const T* value, std::size_t count) noexcept {
    return (!count || value) && count <= std::numeric_limits<std::ptrdiff_t>::max() / sizeof(T);
}

inline std::string_view keyView(RgnSessionKey value) {
    if (!value.length)
        return {};
    if (!readable(value.bytes, value.length))
        throw std::invalid_argument("Invalid key storage");
    return {value.bytes, value.length};
}
} // namespace rgn_c
