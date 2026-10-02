#pragma once
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

namespace beyond_the_stars::planning_detail {
/// Additive line integral of unit pressure through a fixed-world region.
/// This is a cost primitive, never a collision certificate.
[[nodiscard]] inline double spatialPressureLength(Vec3 from, Vec3 to, const Aabb& bounds) {
    const auto interval = intersectSegmentAabb(from, to, bounds);
    return interval.hit ? static_cast<double>(distance(from, to))
                              * static_cast<double>(interval.exit - interval.entry)
                        : 0.;
}
} // namespace beyond_the_stars::planning_detail
