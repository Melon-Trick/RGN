#include <beyond_the_stars/motion/control/controller_step_transaction.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/reservation_wait.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cmath>
#include <optional>

namespace beyond_the_stars {
namespace motion_detail {
std::optional<MovementCommand>
stationaryReservationWait(const MovementController& controller,
                          const NavigationReservationExecution& execution,
                          const MovementState& state,
                          float deltaTime,
                          double seconds) {
    if (state.velocity != Vec3{} || state.acceleration != Vec3{})
        return {};
    const auto sample = execution.table->sample(execution.revision, execution.identity, seconds);
    if (sample.status != ReservationStatus::success || sample.velocity != Vec3{}
        || sample.nextSeconds < seconds + static_cast<double>(deltaTime))
        return {};
    const auto* plan = controller.motionPlan();
    if (plan && plan->path().length == 0)
        return {};
    if (plan && plan->constraint()
        && (!plan->constraint()->contains(state.position)
            || !plan->constraint()->permitsSegment(
                state.position, state.position, plan->clearanceRadius())))
        return {};
    MovementCommand command;
    command.target = state.position;
    command.desiredDirection = state.forward.normalized(0);
    command.desiredForward = state.forward;
    command.desiredUp = state.up;
    command.valid = true;
    return command;
}
} // namespace motion_detail
NavigationReservedMovement executeReservedMovement(MovementController& controller,
                                                   const NavigationReservationExecution& execution,
                                                   const MovementState& state,
                                                   float deltaTime,
                                                   bool actionDeparture) {
    NavigationReservedMovement result;
    const auto* plan = controller.motionPlan();
    if (!execution.valid() || !controller.valid() || execution.radius < controller.agent().radius
        || !state.valid() || !std::isfinite(deltaTime) || deltaTime <= 0 || !plan
        || plan->segmentCount() != 1 || plan->departure(0))
        return result;
    const double seconds = execution.table->info().seconds;
    motion_detail::ControllerStepTransaction transaction(controller);
    const auto wait =
        motion_detail::stationaryReservationWait(controller, execution, state, deltaTime, seconds);
    MovementCommand movement;
    bool waiting = wait.has_value();
    if (wait) {
        // A zero-velocity reservation can be either a delayed departure or goal dwell. Let the
        // controller recognize a physical arrival, but do not consume its cursor during a wait.
        motion_detail::ControllerStepTransaction probe(controller);
        auto candidate = controller.update(state, deltaTime);
        if (candidate.valid && candidate.reachedPathEnd && candidate.desiredVelocity == Vec3{}
            && candidate.desiredAcceleration == Vec3{}) {
            movement = candidate;
            waiting = false;
            probe.commit();
        } else {
            movement = *wait;
        }
    } else {
        movement = controller.update(state, deltaTime);
    }
    if (!movement.valid)
        return result;
    result.reservation = execution.table->checkStep(
        execution.revision,
        execution.identity,
        execution.radius,
        {state.position + execution.centerOffset, seconds},
        {state.position
             + (actionDeparture && movement.reachedPathEnd ? Vec3{}
                                                           : movement.desiredVelocity * deltaTime)
             + execution.centerOffset,
         seconds + static_cast<double>(deltaTime)});
    if (result.reservation.status != ReservationStatus::success)
        return result;
    // Proximity cannot discard residual momentum before the reserved goal dwell.
    if (!actionDeparture && movement.reachedPathEnd
        && (movement.desiredVelocity != Vec3{} || movement.desiredAcceleration != Vec3{}))
        movement.reachedPathEnd = false;
    result.movement = movement;
    result.waiting = waiting;
    transaction.commit();
    return result;
}
} // namespace beyond_the_stars
