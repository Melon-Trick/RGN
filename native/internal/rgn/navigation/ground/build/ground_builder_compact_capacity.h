#pragma once

#include <cstddef>
#include <ground_builder.h>
#include <limits>
#include <optional>

namespace rgnGroundBuildCompactInternal {
inline constexpr unsigned int maximumCellIndex =
    (1U << rgnGroundBuildCompactEncoding::indexBits) - 1U;
inline constexpr unsigned int maximumColumnSpanCount =
    (1U << rgnGroundBuildCompactEncoding::countBits) - 1U;

// Borrow a finite, acyclic raw field. Validate the exact prefixes/counts that
// compaction writes, not an invented user quota. The final column may end beyond
// maximumCellIndex when its first index and count both fit their fields. Columns without walkable
// spans use zero index/count, including non-null raw lists containing only voids. No
// geometry/policy is clamped. Replaces the old counting traversal: O(c+s) time for c columns/s
// linked spans, O(1) auxiliary/retained memory, no allocation, callbacks or output mutation. The
// caller retains exclusive lifetime/read stability for this synchronous borrow.
[[nodiscard]] inline std::optional<int>
prepareSpanCount(const rgnGroundBuildHeightfield& source) noexcept {
    static_assert(maximumCellIndex + maximumColumnSpanCount
                  <= static_cast<unsigned int>(std::numeric_limits<int>::max()));
    if (source.width <= 0 || source.height <= 0 || source.spans == nullptr
        || source.width > std::numeric_limits<int>::max() / source.height)
        return std::nullopt;
    const int columns = source.width * source.height;
    if (static_cast<std::size_t>(columns)
        > std::numeric_limits<std::size_t>::max() / sizeof(rgnGroundBuildCompactCell))
        return std::nullopt;
    unsigned int total{};
    for (int column = 0; column < columns; ++column) {
        const auto* span = source.spans[column];
        unsigned int count{};
        for (; span != nullptr; span = span->next) {
            if (span->area == RGN_GROUND_BUILD_NULL_AREA)
                continue;
            if (count == maximumColumnSpanCount)
                return std::nullopt;
            ++count;
        }
        if (count != 0 && total > maximumCellIndex)
            return std::nullopt;
        total += count;
    }
    if (static_cast<std::size_t>(total)
        > std::numeric_limits<std::size_t>::max() / sizeof(rgnGroundBuildCompactSpan))
        return std::nullopt;
    return static_cast<int>(total);
}
} // namespace rgnGroundBuildCompactInternal
