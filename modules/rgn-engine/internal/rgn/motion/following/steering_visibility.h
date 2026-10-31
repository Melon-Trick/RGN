#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>
#include <numeric>

namespace rgn::motion_detail {

struct SteeringLeg {
    Vec3 from;
    Vec3 to;
};
// Local geometric proposal only; no cursor, support grant or motion authority.
struct CornerContinuation {
    Vec3 direction{};
    float span{};
};
// Pure leg predicates: widened finite binary32 geometry, O(1) scalar work
// and stack storage; no allocation, oracle, lifecycle or progress authority.
// Collinearity uses exact widened products, with no behavioral angle threshold.
inline bool forwardCollinear(Vec3 start, Vec3 corner, Vec3 end) noexcept {
    // Widen before subtraction: finite binary32 differences/products, including
    // subnormals, fit binary64. No metric/angle tolerance or new behavioral knob.
    const double ax = double(corner.x) - double(start.x);
    const double ay = double(corner.y) - double(start.y);
    const double az = double(corner.z) - double(start.z);
    const double bx = double(end.x) - double(corner.x);
    const double by = double(end.y) - double(corner.y);
    const double bz = double(end.z) - double(corner.z);
    if ((ax == 0 && ay == 0 && az == 0) || (bx == 0 && by == 0 && bz == 0))
        return true;
    return ax * bx + ay * by + az * bz > 0 && ax * by == ay * bx && ax * bz == az * bx
           && ay * bz == az * by;
}

// A look-ahead may carry the observed body beyond a waypoint without entering its arrival
// radius. An incoming near-zero seam can then point opposite to the outgoing route. Recognize
// progress only on that outgoing ray, within the user's lateral tolerance and look-ahead window.
// This is an ordered progress predicate, NOT a support certificate: the caller still checks its
// ordinary next-waypoint shortcut. Finite binary32 inputs are widened before subtraction;
// squared differences/products fit binary64, including subnormal-length outgoing legs.
// O(1) time/storage; no oracle, allocation or retained state and no CPU improvement claimed.
inline bool passedOutgoingLeg(
    Vec3 position, Vec3 waypoint, Vec3 end, float tolerance, float lookAhead) noexcept {
    const double dx = static_cast<double>(end.x) - static_cast<double>(waypoint.x);
    const double dy = static_cast<double>(end.y) - static_cast<double>(waypoint.y);
    const double dz = static_cast<double>(end.z) - static_cast<double>(waypoint.z);
    const double px = static_cast<double>(position.x) - static_cast<double>(waypoint.x);
    const double py = static_cast<double>(position.y) - static_cast<double>(waypoint.y);
    const double pz = static_cast<double>(position.z) - static_cast<double>(waypoint.z);
    const double squared = dx * dx + dy * dy + dz * dz;
    const double projection = px * dx + py * dy + pz * dz;
    const double window = static_cast<double>(lookAhead);
    if (!(squared > 0) || !(projection > 0) || px * px + py * py + pz * pz > window * window)
        return false;
    const double fraction = projection / squared;
    const double ox = px - fraction * dx;
    const double oy = py - fraction * dy;
    const double oz = pz - fraction * dz;
    const double lateral = static_cast<double>(tolerance);
    return ox * ox + oy * oy + oz * oz <= lateral * lateral;
}

// Neumaier compensated summation, also used for negative consumed lengths. Keep the two
// roundoff-sensitive subtractions ordered (no associative/fast-math reassociation).
// https://doi.org/10.1002/zamm.19740540106
inline void accumulateSteeringLength(double value, double& sum, double& correction) noexcept {
    const double updated = sum + value;
    correction +=
        std::abs(sum) >= std::abs(value) ? (sum - updated) + value : (value - updated) + sum;
    sum = updated;
}

// Wide Euclidean length for finite binary32 coordinates. O(1) scalar work
// and local storage, no callback/allocation or configurable metric margin.
inline double steeringDistance(Vec3 a, Vec3 b) noexcept {
    return std::hypot(
        double(a.x) - double(b.x), double(a.y) - double(b.y), double(a.z) - double(b.z));
}
// Finite binary32 leg coordinates are widened before subtraction/norm. Zero
// legs return zero; no metric threshold, world-up axis or configurable margin.
inline Vec3 normalizedSteeringDirection(SteeringLeg leg) noexcept {
    const auto length = steeringDistance(leg.from, leg.to);
    if (length == 0)
        return {};
    return {float((double(leg.to.x) - double(leg.from.x)) / length),
            float((double(leg.to.y) - double(leg.from.y)) / length),
            float((double(leg.to.z) - double(leg.from.z)) / length)};
}
// Exterior angle bisector of two ordered unit legs. It proposes room outside
// the turn instead of assuming that the incoming ray remains supported beyond
// the corner. Equal/absent outgoing directions keep the incoming continuation.
// Preserve the incoming forward half-space after float conversion as well.
// Pure geometry: O(1) scalar time/local storage, no oracle, allocation, retained
// state or progress authority. The caller keeps user distance/refinement bounds
// and certifies the WHOLE candidate chord; this is no visibility/arrival proof.
// Callback, fitting, backend and reclamation costs remain with their owners.
// Not an asymptotic optimization or universal progress guarantee.
inline Vec3 cornerSteeringDirection(SteeringLeg incoming, SteeringLeg outgoing) noexcept {
    const auto entering = normalizedSteeringDirection(incoming);
    const auto leaving = normalizedSteeringDirection(outgoing);
    if (leaving.lengthSquared() == 0)
        return entering;
    const auto exterior = normalizedSteeringDirection({leaving, entering});
    const double progress =
        (double(incoming.to.x) - double(incoming.from.x)) * double(exterior.x)
        + (double(incoming.to.y) - double(incoming.from.y)) * double(exterior.y)
        + (double(incoming.to.z) - double(incoming.from.z)) * double(exterior.z);
    return progress > 0 ? exterior : entering;
}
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
// An optional exact ordered source landmark, strictly between origin/preview.
// This is a proposal, not a visibility grant or consumed waypoint. One existing
// intermediate query can assess it; the final origin query remains reserved.
template <class Sample>
struct SteeringRefinement {
    float distance{};
    Sample candidate{};
};

template <typename SampleAt>
auto visibleSteeringTarget(const TrajectoryConstraint* constraint,
                           Vec3 position,
                           float clearance,
                           float originDistance,
                           float targetDistance,
                           std::size_t maximumRefinements,
                           SampleAt&& sampleAt,
                           decltype(sampleAt(targetDistance)) exactOrigin = {},
                           SteeringRefinement<decltype(sampleAt(targetDistance))> landmark = {}) {
    const auto sample = [&](float arc) {
        return exactOrigin && arc == originDistance ? exactOrigin : sampleAt(arc);
    };
    const float previewDistance = targetDistance;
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
        // A fixed midpoint sequence can miss a visible route vertex while both
        // its projected origin and all sampled chords are occluded. Spend the
        // LAST nonfinal refinement on that exact source landmark, if supplied.
        // Preserve earlier bisections/successes. A rejected sample never proves
        // that a farther unsampled vertex is hidden: use the original window.
        // R refinements still mean <=R+1 complete chord queries; R=0/1 retains
        // the original order. O(1) extra scalar work/stack, no allocation or
        // retained state; oracle/backend/callback costs remain excluded. This
        // is a sampling correction, not an asymptotic or CPU improvement.
        // Evidence/limits: test/benchmarks/reports/intent-refusal-20261031.
        const bool useLandmark = maximumRefinements > 1 && refinements == maximumRefinements - 2
                                 && landmark.candidate && landmark.distance > originDistance
                                 && landmark.distance < previewDistance;
        float next = useLandmark ? landmark.distance
                     : refinements + 1 == maximumRefinements
                         ? originDistance
                         : std::midpoint(originDistance, targetDistance);
        // An exact landmark may share an arc with a rounded/previous sample.
        // Keep its real arc so the final origin query is still performed.
        if (!useLandmark && next == targetDistance) {
            if (targetDistance == originDistance)
                return decltype(target){};
            next = originDistance;
        }
        targetDistance = next;
        target = useLandmark ? landmark.candidate : sample(targetDistance);
    }
}

} // namespace rgn::motion_detail
