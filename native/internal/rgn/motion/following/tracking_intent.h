#pragma once

#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <limits>
#include <optional>

namespace rgn::motion_detail {
/// Private geometric proposal shared by discrete and fitted tracking producers.
/// The owning producer supplies the user slowdown distance for its additional
/// approach rule, if any. The consumer can reuse its already computed distance
/// to the selected target; it does not infer a policy from curve representation.
/// A missing rule yields positive infinity, the neutral bound, not a new setting.
/// motion.valid remains mandatory. Neither field certifies collision, arrival,
/// observation freshness or admission; controller/plan owners retain those checks.
/// Value only: no borrowed resources, mutation authority, allocation or lifecycle.
struct TrackingIntent {
    NavigationDesiredMotion motion{};
    std::optional<float> approachSlowdownDistance;

    TrackingIntent() = default;
    explicit TrackingIntent(const NavigationDesiredMotion& geometry) noexcept : motion(geometry) {}

    /// Same O(1) arrival calculation as before, with no extra target norm, scan,
    /// oracle, allocation or retained state. The public follower skips this rule.
    /// Stable arithmetic preserves operands/order at the controller call site;
    /// no CPU gain is claimed. Callback/reclamation costs remain with their owners.
    [[nodiscard]] float approachSpeedLimit(float targetDistance) const noexcept {
        return approachSlowdownDistance
                   ? motion.speedLimit * arrivalSpeedScale(targetDistance, *approachSlowdownDistance)
                   : std::numeric_limits<float>::infinity();
    }
};

/// Static adapter over the existing follow() cursor, input and oracle contracts.
/// The caller keeps the immutable source/support alive for the synchronous call.
/// An invalid proposal has an invalid motion and neutral cap, never stale metadata.
/// Use a private follower or the controller's tracking transaction; this port
/// neither publishes an independent tracking state nor advances a physical body.
/// No callback is added or retained. Public follow() remains unchanged; its
/// implementation is neither renamed nor copied. All route work stays in the same
/// producer; this adapter adds O(1) value storage and no retained state/allocations.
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
        TrackingIntent result{follower.follow(position, velocity, step, constraint,
                                               clearance, refinements, finalDestination)};
        // Preserve the retained-discrete approach rule during extraction. Its
        // moving-preview slowdown is a separate, still-open behavioral debt;
        // this producer now owns the decision instead of the consumer guessing.
        if (constraint && result.motion.valid && !result.motion.reachedPathEnd)
            result.approachSlowdownDistance = follower.settings().slowdownDistance;
        return result;
    }
};
} // namespace rgn::motion_detail
