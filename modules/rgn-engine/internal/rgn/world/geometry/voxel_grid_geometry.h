#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>

namespace rgn::detail {

inline constexpr std::array<Int3, 6> cardinalVoxelDirections{
    {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};

template <std::size_t Count>
consteval std::array<Int3, Count> makeVoxelNeighbourDirections() {
    std::array<Int3, Count> result{};
    std::size_t index{};
    for (std::int32_t z = -1; z <= 1; ++z)
        for (std::int32_t y = -1; y <= 1; ++y)
            for (std::int32_t x = -1; x <= 1; ++x) {
                const int axes =
                    static_cast<int>(x != 0) + static_cast<int>(y != 0) + static_cast<int>(z != 0);
                if (axes && (Count != 6 || axes == 1) && (Count != 18 || axes != 3))
                    result[index++] = {x, y, z};
            }
    return result;
}

/// Same deterministic neighbour order for ordinary searches and retained graph captures.
[[nodiscard]] inline std::span<const Int3> voxelNeighbourDirections(int connectivity) noexcept {
    static constexpr auto six = makeVoxelNeighbourDirections<6>();
    static constexpr auto eighteen = makeVoxelNeighbourDirections<18>();
    static constexpr auto twentySix = makeVoxelNeighbourDirections<26>();
    if (connectivity == 6)
        return six;
    if (connectivity == 18)
        return eighteen;
    return twentySix;
}

[[nodiscard]] inline bool gridContains(Int3 dimensions, Int3 coordinate) noexcept {
    return coordinate.x >= 0 && coordinate.y >= 0 && coordinate.z >= 0
           && coordinate.x < dimensions.x && coordinate.y < dimensions.y
           && coordinate.z < dimensions.z;
}

[[nodiscard]] inline Vec3 gridVoxelCenter(Vec3 origin, float voxelSize, Int3 coordinate) noexcept {
    return origin
           + Vec3{(static_cast<float>(coordinate.x) + 0.5F) * voxelSize,
                  (static_cast<float>(coordinate.y) + 0.5F) * voxelSize,
                  (static_cast<float>(coordinate.z) + 0.5F) * voxelSize};
}

[[nodiscard]] inline std::int32_t
gridCoordinateIndex(float value, float origin, float voxelSize, std::int32_t maximum) noexcept {
    return std::clamp(
        static_cast<std::int32_t>(std::floor((value - origin) / voxelSize)), 0, maximum - 1);
}

[[nodiscard]] inline std::optional<Int3>
gridWorldToVoxel(Aabb navigationBounds, float voxelSize, Int3 dimensions, Vec3 point) noexcept {
    if (!point.finite() || !navigationBounds.contains(point) || !std::isfinite(voxelSize)
        || voxelSize <= 0.0F || dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)
        return std::nullopt;
    return Int3{gridCoordinateIndex(point.x, navigationBounds.min.x, voxelSize, dimensions.x),
                gridCoordinateIndex(point.y, navigationBounds.min.y, voxelSize, dimensions.y),
                gridCoordinateIndex(point.z, navigationBounds.min.z, voxelSize, dimensions.z)};
}

[[nodiscard]] inline Aabb gridVoxelBounds(Vec3 origin, float voxelSize, Int3 coordinate) noexcept {
    const Vec3 minimum = origin
                         + Vec3{static_cast<float>(coordinate.x) * voxelSize,
                                static_cast<float>(coordinate.y) * voxelSize,
                                static_cast<float>(coordinate.z) * voxelSize};
    const Vec3 extent{voxelSize, voxelSize, voxelSize};
    return {minimum, minimum + extent};
}

/// Projection onto the infinite-x union of voxel boxes in this grid row.
/// Same rounded y/z bounds and clamp as gridVoxelBounds(...).closestPoint;
/// x is the input point. Grid bounds must be ordered as in gridVoxelBounds.
/// Pure value calculation: no occupancy access, allocation or retained state.
[[nodiscard]] inline Vec3
gridVoxelRowClosestPoint(Vec3 origin, float voxelSize, Int3 row, Vec3 point) noexcept {
    const auto bounds = gridVoxelBounds(origin, voxelSize, row);
    return {point.x,
            std::clamp(point.y, bounds.min.y, bounds.max.y),
            std::clamp(point.z, bounds.min.z, bounds.max.z)};
}

} // namespace rgn::detail
