#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <optional>

namespace beyond_the_stars {

struct RayBoxIntersection {
    float entryDistance{};
    float exitDistance{};
};

[[nodiscard]] SpatialCode spatialEncode(Int3 coordinate) noexcept;
[[nodiscard]] Int3 spatialDecode(SpatialCode code) noexcept;
[[nodiscard]] constexpr SpatialCode parentSpatialCode(SpatialCode child) noexcept {
    return child >> 3U;
}
[[nodiscard]] constexpr SpatialCode firstChildSpatialCode(SpatialCode parent) noexcept {
    return parent << 3U;
}
[[nodiscard]] Vec3 subNodeOffset(std::uint8_t subNodeIndex, float nodeExtent) noexcept;
[[nodiscard]] std::optional<RayBoxIntersection> rayBoxIntersection(
    const Aabb& box, Vec3 rayOrigin, Vec3 rayDirection, float rayLength) noexcept;
[[nodiscard]] float boxDistance(const Aabb& first, const Aabb& second) noexcept;

} // namespace beyond_the_stars
