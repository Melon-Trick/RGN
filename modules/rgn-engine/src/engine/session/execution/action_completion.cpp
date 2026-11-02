#include <rgn/engine/session/execution/action_step.h>

#include <string>
#include <utility>

#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/schedule/controller_preparation_access.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn {
NavigationServiceOutput
NavigationService::Implementation::ActionStep::interrupt(MovementCommand admitted) {
    // Prepare the optional diagnostic before the scalar transition. Reuse the
    // Motion owner's one-shot clear so retired payloads outlive cancellation,
    // reservation checks and the returned output; no destructor sees a partial
    // lifecycle publication. The caller serializes all participating owners.
    motion_detail::ControllerPreparationAccess::ClearPublication clear{step.target.controller};
    std::string message;
    Implementation::setDiagnostic(message,
                                  "physical action interrupted; replan from the observed state");
    // O(1) own commit time and fixed stack storage: no query, allocation or
    // reclamation in clear/scalars/swap. Diagnostic preparation, reservation
    // queries, output construction and final payload reclamation retain their
    // existing costs. No new authority, body response or performance gain.
    static_cast<void>(clear.publish());
    step.target.state = NavigationServiceState::cancelled;
    step.target.pathStatus = PathStatus::cancelled;
    step.target.reservationRecoverable = false;
    step.target.message.swap(message);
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
} // namespace rgn
