#pragma once

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars::ground {

/// Stable lattice identity shared by tile capture and seam generation; no Engine state.
struct TileCoordinate {
    std::int32_t x{};
    std::int32_t y{};

    constexpr bool operator==(const TileCoordinate&) const noexcept = default;
};

struct TileCoordinateHash {
    [[nodiscard]] std::size_t operator()(TileCoordinate coordinate) const noexcept {
        const auto x = static_cast<std::uint32_t>(coordinate.x);
        const auto y = static_cast<std::uint32_t>(coordinate.y);
        const std::uint64_t packed = (static_cast<std::uint64_t>(x) << 32U) | y;
        return static_cast<std::size_t>(packed ^ (packed >> 33U));
    }
};

} // namespace beyond_the_stars::ground
