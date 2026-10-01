#include <beyond_the_stars/motion/control/command_application.h>
#include <beyond_the_stars/motion/control/controller_step_transaction.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>

namespace beyond_the_stars {
bool MovementController::anticipationRequired(const MovementState& state, float deltaTime) const {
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
    return !motionPlan_->constraint()->permitsSegment(
        state.position, coast, motionPlan_->clearanceRadius());
}
bool MovementController::needsAnticipation(const MovementState& state, float deltaTime) {
    if (!anticipationRequired(state, deltaTime))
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

bool MovementController::canStopAtEnd(const MovementState& state, float deltaTime) {
    if (!settings_.maximumPredictionSteps || braking_ || !finalDestination_ || !motionPlan_
        || !motionPlan_->constraint() || !hasTrajectory() || !valid() || !state.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0)
        return false;
    const auto endpoint = trajectory()->sample(trajectory()->length());
    if (!endpoint || distance(state.position, endpoint->position) > settings_.slowdownDistance)
        return false;
    // Certify the complete braking tail with the same rounded commands and terrain oracle.
    // A speculative tail must never consume the live route or progress monitor.
    motion_detail::ControllerStepTransaction transaction(*this);
    const auto intent = followIntent(state, deltaTime, false);
    if (!intent.valid || intent.target != endpoint->position
        || intent.remainingDistance > settings_.slowdownDistance)
        return false;
    auto predicted = state;
    for (std::size_t i = 0; i < settings_.maximumPredictionSteps; ++i) {
        const auto next = updateStep(predicted, deltaTime, false, true);
        if (!next.valid)
            return false;
        motion_detail::applyCommand(predicted, next, deltaTime);
        if (predicted.velocity == Vec3{} && predicted.acceleration == Vec3{})
            return next.reachedPathEnd;
    }
    return false;
}

MovementCommand MovementController::update(const MovementState& state, float deltaTime) {
    {
        motion_detail::ControllerStepTransaction transaction(*this);
        auto result = anticipationRequired(state, deltaTime)
                          ? updateStep(state, deltaTime, needsAnticipation(state, deltaTime))
                          : updateStep(state, deltaTime, false, canStopAtEnd(state, deltaTime));
        if (result.valid) {
            transaction.commit();
            return result;
        }
    }
    // A physical avoidance displacement can make the tracking acceleration infeasible
    // at a support boundary while braking is still admissible. Keep the route and
    // progress monitor active: this is a certified command, not a declared arrival.
    if (braking_ || !motionPlan_ || !motionPlan_->constraint() || state.velocity == Vec3{})
        return {};
    motion_detail::ControllerStepTransaction transaction(*this);
    auto result = updateStep(state, deltaTime, false, true);
    if (result.valid)
        transaction.commit();
    return result;
}
} // namespace beyond_the_stars
