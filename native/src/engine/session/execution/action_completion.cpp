#include <beyond_the_stars/engine/session/execution/action_step.h>

#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
NavigationServiceOutput
NavigationService::Implementation::ActionStep::interrupt(MovementCommand admitted) {
    step.target.controller.clear();
    step.target.state = NavigationServiceState::cancelled;
    step.target.pathStatus = PathStatus::cancelled;
    step.target.reservationRecoverable = false;
    step.target.message = "physical action interrupted; replan from the observed state";
    if (step.dynamics && step.target.reservationExecution) {
        const auto& gate = *step.target.reservationExecution;
        const double seconds = gate.table->info().seconds;
        step.target.reservationResult =
            gate.table->checkStep(gate.revision,
                                  gate.identity,
                                  gate.radius,
                                  {step.state.position + gate.centerOffset, seconds},
                                  {step.state.position + gate.centerOffset,
                                   seconds + static_cast<double>(step.deltaTime)});
        if (step.target.reservationResult->status != ReservationStatus::success)
            return step.finish();
    }
    return step.finish(std::move(admitted));
}
void NavigationService::Implementation::ActionStep::validateLanding() {
    if (!step.service.activateSegment(step.target, step.target.segmentIndex + 1)) {
        step.service.fail(
            step.target, PathStatus::invalidRequest, "next provider segment is not executable");
    } else if (const auto* plan = step.target.controller.motionPlan();
               plan && plan->constraint()
               && (!plan->constraint()->contains(step.state.position)
                   || (plan->clearanceRadius() > 0.0F
                       && !plan->constraint()->permitsSegment(
                           step.state.position, step.state.position, plan->clearanceRadius())))) {
        // Host success confirms the physical action. It does not permit resuming motion on
        // a different floor or outside the destination's certified support surface.
        step.service.fail(step.target,
                          PathStatus::noPath,
                          "action succeeded outside the destination certified support");
    } else if (!step.service.remainingRouteCurrent(step.target, step.target.segmentIndex)) {
        // Validate the acknowledged landing against the original contract first. A newer
        // mesh must not turn a wrong-floor acknowledgement into an automatic recovery.
        step.service.fail(step.target,
                          PathStatus::staleVolume,
                          "remaining route publication changed during action execution");
    }
}
} // namespace beyond_the_stars
