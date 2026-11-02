#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
namespace rgn::motion_detail {
/// Shared geometric tracking. Consumers certify their own physical step before recording progress.
class ControllerIntentAccess final {
public:
    static float lookAheadDistance(const MovementController& c) noexcept {
        return c.settings_.lookAheadDistance;
    }
    static float slowdownDistance(const MovementController& c) noexcept {
        return c.settings_.slowdownDistance;
    }
    static float arrivalRadius(const MovementController& c) noexcept {
        return c.finalDestination_ ? c.settings_.arrivalTolerance : 0.F;
    }
    // The caller also checks geometric proximity. Preserve the controller's ordered
    // prefix, including loops that return close to their starting position.
    static bool arrivalPrefixConsumed(const MovementController& c, Vec3 position) noexcept {
        return arrivalPrefixConsumed(c, position, arrivalRadius(c));
    }
    // Same ordered-prefix check with an explicitly owned observation radius.
    // No cursor/progress/time advance. O(1) retained suffix/arc-length access,
    // no callback/allocation; geometry remains owned by the controller.
    static bool
    arrivalPrefixConsumed(const MovementController& c, Vec3 position, float radius) noexcept {
        if (!(radius > 0))
            return false;
        if (const auto* trajectory = c.trajectory())
            return trajectory->length() - c.trajectoryCursor_ <= radius;
        return c.follower_.hasPath() && c.follower_.remainingDistance(position) <= radius;
    }
    static MovementCommand
    follow(MovementController& c, const MovementState& s, float dt, bool anticipate) {
        return c.followIntent(s, dt, anticipate);
    }
    // Transient geometric stop only. The consumer must fit/certify its physical
    // response; this does not change the caller's braking mode or declare arrival.
    static MovementCommand supportBrake(MovementController& c, const MovementState& s, float dt) {
        return c.supportBrakingIntent(s, dt);
    }
    /// One certified physical step on a private snapshot, without recursive prediction.
    /// The caller accounts for this step in its own forecast budget.
    static MovementCommand step(MovementController& c, const MovementState& s, float dt) {
        return c.updateStep(s, dt, false);
    }
    static void
    record(MovementController& c, const MovementState& s, const MovementCommand& intent, float dt) {
        c.recordIntent(s, intent, dt);
    }
    static bool predict(const MovementController& c, const MovementState& s, float dt) {
        return c.anticipationRequired(s, dt, true);
    }
    static std::size_t predictionSteps(const MovementController& c) {
        return c.settings_.maximumPredictionSteps;
    }
};
} // namespace rgn::motion_detail
