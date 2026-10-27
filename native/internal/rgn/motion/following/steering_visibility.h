#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <numeric>

namespace rgn::motion_detail {

struct SteeringLeg {
    Vec3 from;
    Vec3 to;
};
// Binary32 coordinates are widened before subtraction/products. Squared finite
// displacements fit binary64 even when their float norm underflows/overflows.
inline double squaredSteeringLength(SteeringLeg leg) noexcept {
    const double x = double(leg.to.x) - double(leg.from.x);
    const double y = double(leg.to.y) - double(leg.from.y);
    const double z = double(leg.to.z) - double(leg.from.z);
    return x * x + y * y + z * z;
}
inline double projectedSteeringOffset(Vec3 position, SteeringLeg leg) noexcept {
    return (double(position.x) - double(leg.from.x)) * (double(leg.to.x) - double(leg.from.x))
           + (double(position.y) - double(leg.from.y)) * (double(leg.to.y) - double(leg.from.y))
           + (double(position.z) - double(leg.from.z)) * (double(leg.to.z) - double(leg.from.z));
}
// Read signed alignment with one local ordered direction. Its sign is a geometric
// fact: callers admit transverse preview legs but stop projection before another
// branch. Zero is the forward half-space boundary, not a configurable angle.
// One synchronous leg visit: O(1) time/stack storage, no allocation, callbacks,
// retained cache or controller progress mutation. Visibility/physical checks
// remain with the caller. Positive magnitude depends on leg lengths; only its
// sign selects forward/transverse/returning geometry. No CPU speedup is claimed.
class OrderedSteeringDirection final {
public:
    explicit OrderedSteeringDirection(SteeringLeg heading = {}) noexcept
        : heading_(heading), ready_(squaredSteeringLength(heading) > 0) {}
    double alignment(SteeringLeg leg) noexcept {
        if (leg.from == leg.to)
            return 0;
        if (!ready_) {
            heading_ = leg;
            ready_ = true;
            return squaredSteeringLength(leg);
        }
        const double x = (double(leg.to.x) - double(leg.from.x))
                         * (double(heading_.to.x) - double(heading_.from.x));
        const double y = (double(leg.to.y) - double(leg.from.y))
                         * (double(heading_.to.y) - double(heading_.from.y));
        const double z = (double(leg.to.z) - double(leg.from.z))
                         * (double(heading_.to.z) - double(heading_.from.z));
        return x + y + z;
    }

private:
    SteeringLeg heading_;
    bool ready_{};
};

// Check the observed body before advancing a cursor or declaring arrival. A curve certificate
// alone says nothing about the host's current position or a shortcut toward its look-ahead.
inline bool
steeringStartPermitted(const TrajectoryConstraint* constraint, Vec3 position, float clearance) {
    return !constraint || constraint->permitsSegment(position, position, clearance);
}

// Shared by curve and discrete tracking. sampleAt returns an optional sample with a position.
// One sweep per candidate, at most refinements + 1, with no allocation or duplicate success
// check. Halve arc distance, not world coordinates, so a retry remains on the source route.
// A tracker may supply its exact geometric origin instead of sampleAt(originDistance),
// for example a projection onto its active route leg after avoidance displacement.
// It replaces that origin probe, never adds a query or bypasses certification.
template <typename SampleAt>
auto visibleSteeringTarget(const TrajectoryConstraint* constraint,
                           Vec3 position,
                           float clearance,
                           float originDistance,
                           float targetDistance,
                           std::size_t maximumRefinements,
                           SampleAt&& sampleAt,
                           decltype(sampleAt(targetDistance)) exactOrigin = {}) {
    const auto sample = [&](float arc) {
        return exactOrigin && arc == originDistance ? exactOrigin : sampleAt(arc);
    };
    auto target = sample(targetDistance);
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
        target = sample(targetDistance);
    }
}

} // namespace rgn::motion_detail
