#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <numeric>

namespace beyond_the_stars::motion_detail {

// Check the observed body before advancing a cursor or declaring arrival. A curve certificate
// alone says nothing about the host's current position or a shortcut toward its look-ahead.
inline bool
steeringStartPermitted(const TrajectoryConstraint* constraint, Vec3 position, float clearance) {
    return !constraint || constraint->permitsSegment(position, position, clearance);
}

// Shared by curve and discrete tracking. sampleAt returns an optional sample with a position.
// One sweep per candidate, at most refinements + 1, with no allocation or duplicate success
// check. Halve arc distance, not world coordinates, so a retry remains on the source route.
template <typename SampleAt>
auto visibleSteeringTarget(const TrajectoryConstraint* constraint,
                           Vec3 position,
                           float clearance,
                           float originDistance,
                           float targetDistance,
                           std::size_t maximumRefinements,
                           SampleAt&& sampleAt) {
    auto target = sampleAt(targetDistance);
    for (std::size_t refinements = 0;; ++refinements) {
        if (!target || !constraint
            || constraint->permitsSegment(position, target->position, clearance))
            return target;
        if (refinements == maximumRefinements)
            return decltype(target){};
        // Keep the final permitted query for the exact route origin. A finite
        // sequence of midpoints never reaches it: after avoidance near a corner,
        // every ahead chord can be blocked while this connector remains valid.
        float next = refinements + 1 == maximumRefinements
                         ? originDistance
                         : std::midpoint(originDistance, targetDistance);
        if (next == targetDistance) {
            if (targetDistance == originDistance)
                return decltype(target){};
            next = originDistance;
        }
        targetDistance = next;
        target = sampleAt(targetDistance);
    }
}

} // namespace beyond_the_stars::motion_detail
