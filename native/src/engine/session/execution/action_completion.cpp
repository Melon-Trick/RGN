#include <beyond_the_stars/engine/session/execution/action_step.h>

#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
NavigationServiceOutput
NavigationService::Implementation::ActionStep::interrupt(MovementCommand admitted) {
    target.controller.clear();
    target.state = NavigationServiceState::cancelled;
    target.pathStatus = PathStatus::cancelled;
    target.reservationRecoverable = false;
    target.message = "physical action interrupted; replan from the observed state";
    if (dynamics && target.reservationExecution) {
        const auto& gate = *target.reservationExecution;
        const double seconds = gate.table->info().seconds;
        target.reservationResult = gate.table->checkStep(
            gate.revision,
            gate.identity,
            gate.radius,
            {state.position + gate.centerOffset, seconds},
            {state.position + gate.centerOffset, seconds + static_cast<double>(deltaTime)});
        if (target.reservationResult->status != ReservationStatus::success)
            return finish();
    }
    return finish(std::move(admitted));
}
void NavigationService::Implementation::ActionStep::validateLanding() {
    if (!service.activateSegment(target, target.segmentIndex + 1)) {
        service.fail(target, PathStatus::invalidRequest, "next provider segment is not executable");
    } else if (const auto* plan = target.controller.motionPlan();
               plan && plan->constraint()
               && (!plan->constraint()->contains(state.position)
                   || (plan->clearanceRadius() > 0.0F
                       && !plan->constraint()->permitsSegment(
                           state.position, state.position, plan->clearanceRadius())))) {
        // Host success confirms the physical action. It does not permit resuming motion on
        // a different floor or outside the destination's certified support surface.
        service.fail(target,
                     PathStatus::noPath,
                     "action succeeded outside the destination certified support");
    } else if (!service.remainingRouteCurrent(target, target.segmentIndex)) {
        // Validate the acknowledged landing against the original contract first. A newer
        // mesh must not turn a wrong-floor acknowledgement into an automatic recovery.
        service.fail(target,
                     PathStatus::staleVolume,
                     "remaining route publication changed during action execution");
    }
}
} // namespace beyond_the_stars
