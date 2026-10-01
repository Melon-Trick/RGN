#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstdint>

namespace beyond_the_stars::routing_detail {
/// Stable one-based identities within validated positive fine-grid dimensions.
struct VolumeRoutingGrid {
    Int3 size;
    [[nodiscard]] std::uint64_t identity(Int3 cell) const noexcept {
        return 1 + static_cast<std::uint64_t>(cell.x)
               + static_cast<std::uint64_t>(size.x)
                     * (static_cast<std::uint64_t>(cell.y)
                        + static_cast<std::uint64_t>(size.y) * static_cast<std::uint64_t>(cell.z));
    }
    [[nodiscard]] Int3 coordinate(std::uint64_t node) const noexcept {
        const auto x = static_cast<std::uint64_t>(size.x), y = static_cast<std::uint64_t>(size.y);
        --node;
        return {static_cast<std::int32_t>(node % x),
                static_cast<std::int32_t>((node / x) % y),
                static_cast<std::int32_t>(node / x / y)};
    }
};
} // namespace beyond_the_stars::routing_detail
