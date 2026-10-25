#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/models/navigation_support_state.h>

#include <cmath>
#include <cstddef>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn {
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
namespace {
NavigationDrivenMovement driveMovementStep(MovementController& controller,
                                           const INavigationMotionModel& model,
                                           const NavigationDrivenSettings& settings,
                                           const NavigationDrivenState& observed,
                                           float deltaTime,
                                           bool anticipate) {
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
    const auto intent =
        motion_detail::ControllerIntentAccess::follow(controller, state, deltaTime, anticipate);
    auto command = intent;
    if (!command.valid) {
        result.status = NavigationDrivenStatus::commandRejected;
        return result;
    }
    auto next = observed;
    const bool parked =
        settings.parkingEnabled && (command.reachedPathEnd || controller.isBraking())
        && observed.motion.state.linearVelocity.length() <= settings.parkingSpeed
        && observed.motion.state.angularVelocity.length() <= settings.parkingAngularSpeed
        && motion_detail::permitsDrivenVelocity(
            controller.agent(), state.velocity, state.acceleration, {}, deltaTime);
    if (parked) {
        next.motion.state.linearVelocity = {};
        next.motion.state.angularVelocity = {};
        next.observedAcceleration = -observed.motion.state.linearVelocity / deltaTime;
        next.motion.linearAcceleration = next.observedAcceleration;
        next.motion.angularAcceleration = -observed.motion.state.angularVelocity / deltaTime;
    } else {
        auto forward = observed.motion.state.transform.forward;
        Vec3 angular;
        const auto delta = command.target - observed.motion.state.transform.translation;
        if (!command.reachedPathEnd && !controller.isBraking() && delta.lengthSquared() > 0) {
            forward = delta.normalized(0);
            const auto axis = cross(observed.motion.state.transform.forward, forward);
            const float angle =
                std::atan2(axis.length(), dot(observed.motion.state.transform.forward, forward));
            const auto direction =
                axis.lengthSquared() > 0 ? axis.normalized(0) : observed.motion.state.transform.up;
            angular = direction * (angle / settings.driver.horizon);
        }
        // The geometric bearing is independent of the jerk-limited one-tick velocity.
        // Track the angular rate needed to close it, rather than penalizing every turn.
        const auto reference =
            motion_detail::shapeVelocityIntent(controller.agent(),
                                               state,
                                               command.desiredVelocity,
                                               deltaTime,
                                               0,
                                               true,
                                               controller.isBraking() || command.reachedPathEnd);
        auto driven = motion_detail::driveMotionTarget(
            model,
            settings.driver,
            settings.environment,
            observed.motion.state,
            observed.control,
            motion_detail::MotionDriverTarget{reference.desiredVelocity,
                                              forward,
                                              angular,
                                              &controller.agent(),
                                              observed.observedAcceleration},
            deltaTime);
        result.modelSteps = driven.result.modelSteps;
        if (!driven.admissible) {
            result.status = NavigationDrivenStatus::commandRejected;
            return result;
        }
        next.motion = driven.result.motion;
        next.control = driven.result.control;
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
    motion_detail::ControllerIntentAccess::record(controller, state, intent, deltaTime);
    result.next = next;
    command.desiredVelocity = next.motion.state.linearVelocity;
    command.desiredAcceleration = next.observedAcceleration;
    command.desiredJerk = (next.observedAcceleration - state.acceleration) / deltaTime;
    command.desiredForward = next.motion.state.transform.forward;
    command.desiredUp = next.motion.state.transform.up;
    command.desiredSpeed = command.desiredVelocity.length();
    command.desiredDirection = command.desiredVelocity.normalized(0);
    result.movement = command;
    result.status = parked && next.observedAcceleration == Vec3{}
                        ? NavigationDrivenStatus::parked
                        : NavigationDrivenStatus::advanced;
    transaction.commit();
    return result;
}
} // namespace
NavigationDrivenMovement driveMovement(MovementController& controller,
                                       const INavigationMotionModel& model,
                                       const NavigationDrivenSettings& settings,
                                       const NavigationDrivenState& observed,
                                       float deltaTime) {
    if (!movementPredictionSupportsDriven(controller.predictionMode())) {
        NavigationDrivenMovement unsupported;
        unsupported.status = NavigationDrivenStatus::unsupportedPlan;
        return unsupported;
    }
    bool anticipate{};
    std::size_t work{};
    if (controller.valid() && model.valid() && settings.valid() && observed.valid()
        && std::isfinite(deltaTime) && deltaTime > 0
        && motion_detail::ControllerIntentAccess::predict(
            controller, observed.movementState(), deltaTime)) {
        motion_detail::ControllerStepTransaction preview(controller);
        auto state = observed;
        for (std::size_t i = 0;
             i < motion_detail::ControllerIntentAccess::predictionSteps(controller);
             ++i) {
            const auto step =
                driveMovementStep(controller, model, settings, state, deltaTime, false);
            work += step.modelSteps;
            if (!step.movement.valid) {
                anticipate = true;
                break;
            }
            state = step.next;
            if (step.status == NavigationDrivenStatus::parked)
                break;
        }
    }
    auto result = driveMovementStep(controller, model, settings, observed, deltaTime, anticipate);
    result.modelSteps += work;
    return result;
}
} // namespace rgn
