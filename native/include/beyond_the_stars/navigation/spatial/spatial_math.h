#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <optional>

namespace beyond_the_stars {

/// Parametric entry/exit distances of a finite ray through an AABB.
struct RayBoxIntersection {
    float entryDistance{};
    float exitDistance{};
};

/// Encodes a non-negative voxel coordinate into hierarchical spatial order.
[[nodiscard]] SpatialCode spatialEncode(Int3 coordinate) noexcept;
/// Decodes a spatial code into its voxel coordinate.
[[nodiscard]] Int3 spatialDecode(SpatialCode code) noexcept;
/// Returns the parent code of @p child.
[[nodiscard]] constexpr SpatialCode parentSpatialCode(SpatialCode child) noexcept {
    return child >> 3U;
}
/// Returns the first child code of @p parent.
[[nodiscard]] constexpr SpatialCode firstChildSpatialCode(SpatialCode parent) noexcept {
    return parent << 3U;
}
/// Returns the center offset for octant @p subNodeIndex.
[[nodiscard]] Vec3 subNodeOffset(std::uint8_t subNodeIndex, float nodeExtent) noexcept;
/// Intersects a finite ray and valid box, returning no value on a miss.
[[nodiscard]] std::optional<RayBoxIntersection>
rayBoxIntersection(const Aabb& box, Vec3 rayOrigin, Vec3 rayDirection, float rayLength) noexcept;
/// Returns the minimum Euclidean separation between two valid boxes.
[[nodiscard]] float boxDistance(const Aabb& first, const Aabb& second) noexcept;

} // namespace beyond_the_stars
