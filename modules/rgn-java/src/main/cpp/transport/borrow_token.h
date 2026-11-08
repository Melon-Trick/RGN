// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <atomic>
#include <cstdint>
#include <limits>

namespace rgn_java {
inline std::uint64_t borrowToken() noexcept {
    static std::atomic<std::uint64_t> nextToken{1};
    auto next = nextToken.load(std::memory_order_relaxed);
    // Process-wide tokens cannot be reused, including after saturation.
    while (next != std::numeric_limits<std::uint64_t>::max()) {
        if (nextToken.compare_exchange_weak(next, next + 1, std::memory_order_relaxed))
            return next;
    }
    return 0;
}
} // namespace rgn_java
