#pragma once

#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>

namespace rgn::motion_detail {
/// Distance along the retained continuation to an approach boundary, paired
/// with its owning user's slowdown distance. Observation-local, not a grant.
struct TrackingApproach {
    float distance;
    float slowdownDistance;
};
/// Prepared heading/speed before the controller's actual-derivative certificate.
/// This value owns neither a body, a route cursor nor publication authority.
struct TrackingPreference {
    Vec3 direction;
    float speed;
};
/// Private geometric proposal shared by discrete and fitted tracking producers.
/// The owning producer supplies an actual boundary and the user slowdown distance
/// for its additional approach rule. A clear moving preview alone is not a stop.
/// A missing rule yields positive infinity, the neutral bound, not a new setting.
/// motion.valid remains mandatory. Neither field certifies collision, arrival,
/// observation freshness or admission; controller/plan owners retain those checks.
/// Value only: no borrowed resources, mutation authority, allocation or lifecycle.
struct TrackingIntent {
    NavigationDesiredMotion motion{};
    std::optional<TrackingApproach> approach;
    /// Ordered, visible final endpoint, never a moving preview or intermediate
    /// boundary. Authorizes a terminal proposal, not execution or certification.
    std::optional<Vec3> terminal;

    TrackingIntent() = default;
    explicit TrackingIntent(const NavigationDesiredMotion& geometry) noexcept : motion(geometry) {}

    /// Record only the producer's selected final endpoint; clear stale metadata
    /// for invalid, intermediate or preview proposals. O(1) arithmetic/storage,
    /// no query/allocation or authority; visibility/order remain producer facts.
    void setTerminal(Vec3 endpoint, bool finalDestination, bool capture, bool endpointSelected) {
        terminal =
            motion.valid && finalDestination && capture && endpointSelected && endpoint.finite()
                ? std::optional<Vec3>{endpoint}
                : std::nullopt;
    }

    /// O(1) composition, with no norm, scan, oracle, allocation or retained state.
    /// Boundary preparation belongs to the geometric producer, never this value.
    [[nodiscard]] float approachSpeedLimit() const noexcept {
        return approach ? motion.speedLimit
                              * arrivalSpeedScale(approach->distance, approach->slowdownDistance)
                        : std::numeric_limits<float>::infinity();
    }

    /// Valid motion, finite observation, positive step/slowdown are preconditions.
    /// An unretained path uses its filtered preview. Retained physical execution
    /// prepares the geometric target heading and route speed, preserving the
    /// producer's approach/chord caps; these are distinct, noninterchangeable
    /// preferences. Neither one bypasses dynamics, prediction or swept support.
    /// O(1) time/auxiliary storage, no allocation, callback or retained state.
    /// Geometry/fitting, certificates and reclamation retain their own costs.
    /// This extracts existing policy; no algorithm or performance gain is claimed.
    [[nodiscard]] TrackingPreference
    preference(Vec3 position, float step, float slowdownDistance, bool retained) const noexcept {
        TrackingPreference result{motion.direction, motion.speed};
        if (!retained)
            return result;
        if (!motion.reachedPathEnd)
            result.direction = (motion.target - position).normalized(0);
        const float targetDistance = distance(position, motion.target);
        result.speed =
            motion.reachedPathEnd
                ? 0.F
                : motion.speedLimit * arrivalSpeedScale(motion.remainingDistance, slowdownDistance);
        result.speed = std::min(result.speed, approachSpeedLimit());
        result.speed = std::min(result.speed, targetDistance / step);
        return result;
    }
};

/// Static adapter over the existing follow() cursor, input and oracle contracts.
/// The caller keeps the immutable source/support alive for the synchronous call.
/// An invalid proposal has an invalid motion and neutral cap, never stale metadata.
/// Use a private follower or the controller's tracking transaction; this port
/// neither publishes an independent tracking state nor advances a physical body.
/// No callback is added or retained. Public follow() and this preparation share
/// one geometric kernel; only this port requests boundary metadata. The follower
/// retains one source index for a support-retained approach, restored by the same
/// controller transaction. No allocation or extra support query. This hint never
/// carries an old visibility permission; public geometry/cursor behavior is unchanged.
class PathTrackingProducer final {
public:
    [[nodiscard]] static TrackingIntent follow(NavigationPathFollower& follower,
                                               Vec3 position,
                                               Vec3 velocity,
                                               float step,
                                               const TrajectoryConstraint* constraint,
                                               float clearance,
                                               std::size_t refinements,
                                               bool finalDestination) {
        return follower.prepareTracking(
            position, velocity, step, constraint, clearance, refinements, finalDestination, true);
    }
};
} // namespace rgn::motion_detail
