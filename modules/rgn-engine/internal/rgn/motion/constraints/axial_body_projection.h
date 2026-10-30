#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstdint>
#include <optional>

namespace rgn::motion_detail {
/// Immutable world-space body envelope: orthogonal projection onto the plane
/// without axis is contained in a disc of radius. This certificate says nothing
/// about length along the removed axis. Coordinate removal is exact; no tilted
/// projection or orientation interpolation is implied. Owned by value in captures.
struct AxialBodyProjection {
    std::uint8_t axis{};
    float radius{};
    [[nodiscard]] bool valid() const noexcept {
        return axis < 3 && std::isfinite(radius) && radius >= 0;
    }
    constexpr bool operator==(const AxialBodyProjection&) const noexcept = default;
};
/// Exact coordinate-axis recognition; near-axis bodies retain their sphere bound.
[[nodiscard]] inline std::optional<std::uint8_t> exactCoordinateAxis(Vec3 unit) noexcept {
    if (std::abs(unit.x) == 1 && unit.y == 0 && unit.z == 0)
        return 0;
    if (std::abs(unit.y) == 1 && unit.x == 0 && unit.z == 0)
        return 1;
    if (std::abs(unit.z) == 1 && unit.x == 0 && unit.y == 0)
        return 2;
    return {};
}
[[nodiscard]] inline Vec3 removeCoordinate(Vec3 point, std::uint8_t axis) noexcept {
    if (axis == 0)
        point.x = 0;
    else if (axis == 1)
        point.y = 0;
    else
        point.z = 0;
    return point;
}
/// Substitution must preserve every previously used envelope, including sphere
/// tests. The caller separately checks the enclosing sphere and world centre.
[[nodiscard]] inline bool
preservesAxialProjection(const std::optional<AxialBodyProjection>& previous,
                         const std::optional<AxialBodyProjection>& current,
                         float currentSphere) noexcept {
    return !previous || currentSphere <= previous->radius
           || (current && current->axis == previous->axis && current->radius <= previous->radius);
}
} // namespace rgn::motion_detail
