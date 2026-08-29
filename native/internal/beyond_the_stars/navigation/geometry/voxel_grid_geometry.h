#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace beyond_the_stars::detail {

inline constexpr std::array<Int3, 6> cardinalVoxelDirections{{
    {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
    {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};

[[nodiscard]] inline bool gridContains(
    Int3 dimensions, Int3 coordinate) noexcept {
    return coordinate.x >= 0 && coordinate.y >= 0 && coordinate.z >= 0 &&
           coordinate.x < dimensions.x && coordinate.y < dimensions.y &&
           coordinate.z < dimensions.z;
}

[[nodiscard]] inline Vec3 gridVoxelCenter(
    Vec3 origin, float voxelSize, Int3 coordinate) noexcept {
    return origin +
           Vec3{(static_cast<float>(coordinate.x) + 0.5F) * voxelSize,
                (static_cast<float>(coordinate.y) + 0.5F) * voxelSize,
                (static_cast<float>(coordinate.z) + 0.5F) * voxelSize};
}

[[nodiscard]] inline std::int32_t gridCoordinateIndex(
    float value, float origin, float voxelSize,
    std::int32_t maximum) noexcept {
    return std::clamp(
        static_cast<std::int32_t>(
            std::floor((value - origin) / voxelSize)),
        0, maximum - 1);
}

[[nodiscard]] inline std::optional<Int3> gridWorldToVoxel(
    Aabb navigationBounds, float voxelSize, Int3 dimensions,
    Vec3 point) noexcept {
    if (!point.finite() || !navigationBounds.contains(point) ||
        !std::isfinite(voxelSize) || voxelSize <= 0.0F ||
        dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)
        return std::nullopt;
    return Int3{
        gridCoordinateIndex(
            point.x, navigationBounds.min.x, voxelSize, dimensions.x),
        gridCoordinateIndex(
            point.y, navigationBounds.min.y, voxelSize, dimensions.y),
        gridCoordinateIndex(
            point.z, navigationBounds.min.z, voxelSize, dimensions.z)};
}

[[nodiscard]] inline Aabb gridVoxelBounds(
    Vec3 origin, float voxelSize, Int3 coordinate) noexcept {
    const Vec3 minimum =
        origin + Vec3{static_cast<float>(coordinate.x) * voxelSize,
                      static_cast<float>(coordinate.y) * voxelSize,
                      static_cast<float>(coordinate.z) * voxelSize};
    const Vec3 extent{voxelSize, voxelSize, voxelSize};
    return {minimum, minimum + extent};
}

} // namespace beyond_the_stars::detail
