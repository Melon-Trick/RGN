#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/reservation/wait.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cmath>
#include <optional>

namespace rgn {
NavigationReservedDrivenMovement
motion_detail::executeReservedDrivenPreparation(MovementController& controller,
                                                const IDrivenMovementPreparation& preparation,
                                                const NavigationDrivenSettings& dynamics,
                                                const NavigationDrivenState& observed,
                                                const NavigationReservationExecution& execution,
                                                float deltaTime,
                                                std::optional<NavigationDrivenStepOrigin>& origin) {
    origin.reset();
    NavigationReservedDrivenMovement result;
    const auto* plan = controller.motionPlan();
    if (!execution.valid() || !controller.valid() || execution.radius < controller.agent().radius
        || !observed.valid() || !dynamics.valid() || !preparation.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0 || !plan || plan->segmentCount() != 1
        || plan->departure(0))
        return result;
    const auto state = observed.movementState();
    const double seconds = execution.table->info().seconds;
    motion_detail::ControllerStepTransaction transaction(controller);
    const auto wait = dynamics.parkingEnabled && observed.motion.state.angularVelocity == Vec3{}
                          ? motion_detail::stationaryReservationWait(
                                controller, execution, state, deltaTime, seconds)
                          : std::nullopt;
    NavigationDrivenMovement proposal;
    std::optional<NavigationDrivenStepOrigin> proposalOrigin;
    if (wait) {
        proposalOrigin = NavigationDrivenStepOrigin::reservedHold;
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
        proposal = preparation.prepare(controller, dynamics, observed, deltaTime, proposalOrigin);
    }
    // Rejected candidates still spent this model work; rollback cannot refund it.
    // O(1) time and space: copy the measured count, without another model call,
    // callback or allocation. Candidate state remains private until admission.
    result.driven.modelSteps = proposal.modelSteps;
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
    origin = proposalOrigin;
    transaction.commit();
    return result;
}
NavigationReservedDrivenMovement
executeReservedDrivenMovement(MovementController& controller,
                              const INavigationMotionModel& model,
                              const NavigationDrivenSettings& dynamics,
                              const NavigationDrivenState& observed,
                              const NavigationReservationExecution& execution,
                              float deltaTime,
                              std::optional<NavigationDrivenStepOrigin>& origin) {
    const motion_detail::ModelDrivenMovementPreparation preparation{model};
    return motion_detail::executeReservedDrivenPreparation(
        controller, preparation, dynamics, observed, execution, deltaTime, origin);
}
NavigationReservedDrivenMovement
executeReservedDrivenMovement(MovementController& controller,
                              const INavigationMotionModel& model,
                              const NavigationDrivenSettings& dynamics,
                              const NavigationDrivenState& observed,
                              const NavigationReservationExecution& execution,
                              float deltaTime) {
    std::optional<NavigationDrivenStepOrigin> origin;
    return executeReservedDrivenMovement(
        controller, model, dynamics, observed, execution, deltaTime, origin);
}
} // namespace rgn
