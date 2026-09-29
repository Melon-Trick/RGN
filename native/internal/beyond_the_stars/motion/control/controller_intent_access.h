#pragma once
#include <beyond_the_stars/motion/control/movement_controller.h>
namespace beyond_the_stars::motion_detail {
/// Shared geometric tracking. Consumers certify their own physical step before recording progress.
class ControllerIntentAccess final {
public:
    static MovementCommand
    follow(MovementController& c, const MovementState& s, float dt, bool anticipate) {
        return c.followIntent(s, dt, anticipate);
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
