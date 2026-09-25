#include <beyond_the_stars/motion/control/controller_step_transaction.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>

#include <cmath>

namespace beyond_the_stars {
bool NavigationDrivenState::valid() const noexcept {
    return motion.valid() && control.valid() && observedAcceleration.finite()
           && validSupportState(support);
}
MovementState NavigationDrivenState::movementState() const noexcept {
    return {motion.state.transform.translation,
            motion.state.linearVelocity,
            observedAcceleration,
            motion.state.transform.forward,
            motion.state.transform.up,
            support};
}
bool NavigationDrivenSettings::valid() const noexcept {
    return driver.valid() && environment.valid() && std::isfinite(parkingSpeed) && parkingSpeed >= 0
           && std::isfinite(parkingAngularSpeed) && parkingAngularSpeed >= 0;
}
NavigationDrivenMovement driveMovement(MovementController& controller,
                                       const INavigationMotionModel& model,
                                       const NavigationDrivenSettings& settings,
                                       const NavigationDrivenState& observed,
                                       float deltaTime) {
    NavigationDrivenMovement result;
    if (!controller.valid() || !model.valid() || !settings.valid() || !observed.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0)
        return result;
    const auto* plan = controller.motionPlan();
    if (!plan || plan->segmentCount() != 1 || plan->departure(0) || !plan->constraint()) {
        result.status = NavigationDrivenStatus::unsupportedPlan;
        return result;
    }
    motion_detail::ControllerStepTransaction transaction(controller);
    const auto state = observed.movementState();
    const auto command = controller.update(state, deltaTime);
    if (!command.valid) {
        result.status = NavigationDrivenStatus::commandRejected;
        return result;
    }
    auto next = observed;
    const bool parked =
        settings.parkingEnabled && (command.reachedPathEnd || controller.isBraking())
        && observed.motion.state.linearVelocity.length() <= settings.parkingSpeed
        && observed.motion.state.angularVelocity.length() <= settings.parkingAngularSpeed;
    if (parked) {
        next.motion.state.linearVelocity = {};
        next.motion.state.angularVelocity = {};
        next.observedAcceleration = {};
    } else {
        auto driven = driveMotionModel(model,
                                       settings.driver,
                                       settings.environment,
                                       observed.motion.state,
                                       observed.control,
                                       command.desiredVelocity,
                                       deltaTime);
        result.modelSteps = driven.modelSteps;
        next.motion = driven.motion;
        next.control = driven.control;
        next.observedAcceleration =
            (next.motion.state.linearVelocity - observed.motion.state.linearVelocity) / deltaTime;
    }
    if (!next.valid())
        return result;
    if (!plan->constraint()->permitsSegment(
            state.position, next.motion.state.transform.translation, plan->clearanceRadius())) {
        result.status = NavigationDrivenStatus::supportRejected;
        return result;
    }
    result.next = next;
    result.movement = command;
    result.status = parked ? NavigationDrivenStatus::parked : NavigationDrivenStatus::advanced;
    transaction.commit();
    return result;
}
} // namespace beyond_the_stars
