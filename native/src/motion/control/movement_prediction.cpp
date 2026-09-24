#include <beyond_the_stars/motion/control/command_application.h>
#include <beyond_the_stars/motion/control/controller_step_transaction.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>

namespace beyond_the_stars {
bool MovementController::needsAnticipation(const MovementState& state, float deltaTime) {
    if (!settings_.maximumPredictionSteps || !motionPlan_ || !motionPlan_->constraint()
        || !hasTrajectory() || braking_ || !valid() || !state.valid() || !std::isfinite(deltaTime)
        || deltaTime <= 0)
        return false;
    // These policies already anticipate curvature on every step; forecasting cannot enable
    // anything more. A discrete fallback does not consume the curve anticipation flag either.
    if (smoothingOptimizer(settings_.motionPlan.smoothing.mode) != SmoothingOptimizer::none)
        return false;
    // Avoid a rollout when coasting stays supported throughout the braking/jerk response
    // horizon. This is a broad-phase trigger, not a stopping-distance certificate.
    const float responseDistance = state.velocity.lengthSquared() / (2 * agent_.maximumDeceleration)
                                   + state.velocity.length()
                                         * (agent_.maximumAcceleration + agent_.maximumDeceleration)
                                         / agent_.maximumJerk;
    const auto coast = state.position + state.velocity.normalized(0) * responseDistance;
    if (motionPlan_->constraint()->permitsSegment(
            state.position, coast, motionPlan_->clearanceRadius()))
        return false;

    // Reuse the actual controller, including all tracking state. Roll back progression on
    // every return/exception, with no source copy, allocation or repeated path validation.
    motion_detail::ControllerStepTransaction prediction(*this);
    auto predicted = state;
    for (std::size_t step = 0; step < settings_.maximumPredictionSteps; ++step) {
        const auto next = updateStep(predicted, deltaTime, false);
        if (!next.valid)
            return true;
        motion_detail::applyCommand(predicted, next, deltaTime);
        if (next.reachedPathEnd)
            break;
    }
    return false;
}

MovementCommand MovementController::update(const MovementState& state, float deltaTime) {
    return updateStep(state, deltaTime, needsAnticipation(state, deltaTime));
}
} // namespace beyond_the_stars
