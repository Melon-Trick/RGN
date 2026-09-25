#include <beyond_the_stars/motion/control/controller_step_transaction.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/reservation_wait.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cmath>
#include <optional>

namespace beyond_the_stars {
NavigationReservedDrivenMovement
executeReservedDrivenMovement(MovementController& controller,
                              const INavigationMotionModel& model,
                              const NavigationDrivenSettings& dynamics,
                              const NavigationDrivenState& observed,
                              const NavigationReservationExecution& execution,
                              float deltaTime) {
    NavigationReservedDrivenMovement result;
    const auto* plan = controller.motionPlan();
    if (!execution.valid() || !controller.valid() || execution.radius < controller.agent().radius
        || !observed.valid() || !dynamics.valid() || !model.valid() || !std::isfinite(deltaTime)
        || deltaTime <= 0 || !plan || plan->segmentCount() != 1 || plan->departure(0))
        return result;
    const auto state = observed.movementState();
    const double seconds = execution.table->info().seconds;
    motion_detail::ControllerStepTransaction transaction(controller);
    const auto wait = dynamics.parkingEnabled && observed.motion.state.angularVelocity == Vec3{}
                          ? motion_detail::stationaryReservationWait(
                                controller, execution, state, deltaTime, seconds)
                          : std::nullopt;
    NavigationDrivenMovement proposal;
    if (wait) {
        proposal.next = observed;
        proposal.movement = *wait;
        proposal.status = NavigationDrivenStatus::parked;
        result.waiting = true;
        motion_detail::ControllerStepTransaction probe(controller);
        const auto candidate = controller.update(state, deltaTime);
        if (candidate.valid && candidate.reachedPathEnd) {
            proposal.movement = candidate;
            result.waiting = false;
            probe.commit();
        }
    } else {
        proposal = driveMovement(controller, model, dynamics, observed, deltaTime);
    }
    if (proposal.status != NavigationDrivenStatus::advanced
        && proposal.status != NavigationDrivenStatus::parked) {
        result.driven.status = proposal.status;
        return result;
    }
    result.reservation = execution.table->checkStep(
        execution.revision,
        execution.identity,
        execution.radius,
        {state.position + execution.centerOffset, seconds},
        {proposal.next.motion.state.transform.translation + execution.centerOffset,
         seconds + static_cast<double>(deltaTime)});
    if (result.reservation.status != ReservationStatus::success) {
        result.waiting = false;
        return result;
    }
    // Destination proximity alone cannot discard model momentum.
    if (proposal.status != NavigationDrivenStatus::parked)
        proposal.movement.reachedPathEnd = false;
    result.driven = proposal;
    transaction.commit();
    return result;
}
} // namespace beyond_the_stars
