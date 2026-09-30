#include <beyond_the_stars/engine/session/execution/movement_step.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>

#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_driven_motion.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
MovementCommand NavigationService::Implementation::MovementStep::computeMovement() {
    MovementCommand movement;
    if (step.dynamics) {
        if (step.target.reservationExecution) {
            auto reserved = executeReservedDrivenMovement(step.target.controller,
                                                          *step.dynamics->model,
                                                          step.dynamics->settings,
                                                          step.dynamics->observed,
                                                          *step.target.reservationExecution,
                                                          step.deltaTime);
            step.target.reservationResult = reserved.reservation;
            step.driven = std::move(reserved.driven);
        } else {
            step.driven = driveMovement(step.target.controller,
                                        *step.dynamics->model,
                                        step.dynamics->settings,
                                        step.dynamics->observed,
                                        step.deltaTime);
        }
        movement = step.driven->movement;
        if (step.driven->status != NavigationDrivenStatus::parked)
            movement.reachedPathEnd = false;
        step.driven->movement = movement;
    } else if (step.target.reservationExecution) {
        const auto reserved = executeReservedMovement(
            step.target.controller,
            *step.target.reservationExecution,
            step.state,
            step.deltaTime,
            step.target.plan && step.target.plan->departure(step.target.segmentIndex));
        step.target.reservationResult = reserved.reservation;
        movement = reserved.movement;
    } else {
        movement = step.target.controller.update(step.state, step.deltaTime);
    }
    return movement;
}
void NavigationService::Implementation::MovementStep::rejectMovement() {
    // Keep occupied reservations after rejection; neither a replan nor a logical stop
    // makes the physical body disappear or authorizes a replacement schedule.
    if (step.target.reservationExecution) {
        step.target.reservationRecoverable = true;
        step.target.state = NavigationServiceState::failed;
        step.target.pathStatus = PathStatus::invalidRequest;
        Implementation::setDiagnostic(
            step.target.message, "movement rejected; coordinated reservation recovery required");
    } else {
        step.service.fail(step.target,
                          PathStatus::noPath,
                          "movement controller rejected the active path segment");
    }
}

} // namespace beyond_the_stars
