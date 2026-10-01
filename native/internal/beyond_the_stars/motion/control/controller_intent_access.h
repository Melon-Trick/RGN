#pragma once
#include <beyond_the_stars/motion/control/movement_controller.h>
namespace beyond_the_stars::motion_detail {
/// Shared geometric tracking. Consumers certify their own physical step before recording progress.
class ControllerIntentAccess final {
public:
    static float arrivalRadius(const MovementController& c) noexcept {
        return c.finalDestination_ ? c.settings_.arrivalTolerance : 0.F;
    }
    // The caller also checks geometric proximity. Preserve the controller's ordered
    // prefix, including loops that return close to their starting position.
    static bool arrivalPrefixConsumed(const MovementController& c, Vec3 position) noexcept {
        const float radius = arrivalRadius(c);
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
        return c.anticipationRequired(s, dt);
    }
    static std::size_t predictionSteps(const MovementController& c) {
        return c.settings_.maximumPredictionSteps;
    }
};
} // namespace beyond_the_stars::motion_detail
