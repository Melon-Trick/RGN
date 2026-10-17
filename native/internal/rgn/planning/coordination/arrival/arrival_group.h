#pragma once
#include <rgn/planning/coordination/arrival/arrival_layout.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

namespace rgn::planning_detail {
/// Shared tangent basis, clearance pitch and geometry order. It borrows one immutable
/// observation snapshot, allocates nothing and rejects unreadable/common-goal incompatible data.
struct ArrivalGroupGeometry {
    Vec3 along, across;
    std::size_t count{}, rank{};
    float pitch{};
};
[[nodiscard]] inline std::optional<ArrivalGroupGeometry>
inspectArrivalGroup(const ArrivalLayoutContext& context, const ArrivalLayoutOccupant& self) {
    if (!self.start.finite() || !self.goal.finite() || !self.up.finite())
        return std::nullopt;
    const auto up = self.up.normalized(0);
    if (!up.finite() || up == Vec3{})
        return std::nullopt;
    // Cartesian axes choose orientation only, never a distance or behavioral setting.
    const auto axis = std::abs(up.x) <= std::abs(up.y) && std::abs(up.x) <= std::abs(up.z)
                          ? Vec3{1, 0, 0}
                      : std::abs(up.y) <= std::abs(up.z) ? Vec3{0, 1, 0}
                                                         : Vec3{0, 0, 1};
    ArrivalGroupGeometry result;
    result.along = (axis - up * dot(axis, up)).normalized(0);
    result.across = cross(up, result.along);
    for (std::size_t index = 0; index < context.occupants.size(); ++index) {
        const auto observation = context.occupants.at(index);
        if (!observation)
            return std::nullopt;
        const auto& other = *observation;
        if (other.goal != self.goal)
            continue;
        if (!other.start.finite() || !other.goal.finite() || !other.up.finite()
            || other.up.normalized(0) != up || !std::isfinite(other.radius) || other.radius < 0
            || !std::isfinite(other.waypointTolerance) || other.waypointTolerance <= 0
            || !std::isfinite(other.arrivalTolerance) || other.arrivalTolerance <= 0)
            return std::nullopt;
        ++result.count;
        result.pitch =
            std::max(result.pitch, 2 * (other.radius + context.margin + other.waypointTolerance));
        const auto delta = other.start - self.start;
        const auto lateral = dot(delta, result.across);
        const auto longitudinal = dot(delta, result.along);
        const auto vertical = dot(delta, up);
        if (!std::isfinite(lateral) || !std::isfinite(longitudinal) || !std::isfinite(vertical))
            return std::nullopt;
        result.rank += static_cast<std::size_t>(
            lateral < 0
            || (lateral == 0 && (longitudinal < 0 || (longitudinal == 0 && vertical < 0))));
    }
    return std::isfinite(result.pitch) ? std::optional{result} : std::nullopt;
}
} // namespace rgn::planning_detail
