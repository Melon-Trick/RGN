#pragma once

#include <BeyondTheStars/Navigation/NavigationTypes.h>

namespace beyond_the_stars::detail {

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
