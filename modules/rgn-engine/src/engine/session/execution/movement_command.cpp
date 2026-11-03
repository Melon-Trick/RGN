#include <rgn/engine/session/execution/movement_step.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>

#include <optional>
#include <type_traits>
#include <utility>

#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_driven_motion.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn {
NavigationService::Implementation::MovementStep::PreparedMovement
NavigationService::Implementation::MovementStep::prepareMovement() {
    PreparedMovement prepared;
    auto& movement = prepared.movement;
    if (step.dynamics) {
        // Capture before any controller update can complete/replace this segment.
        // This copies an existing certificate value, with O(1) retained space;
        // the plan accessor keeps its existing traversal cost. No oracle/model
        // callback, allocation, work credit or physical authority is introduced.
        const auto* preparedPlan =
            step.drivenReceipt ? step.target.controller.motionPlan() : nullptr;
        const auto preparedStamp = preparedPlan ? preparedPlan->constraintStamp() : std::nullopt;
        std::optional<NavigationDrivenStepOrigin> origin;
        if (step.target.reservationExecution) {
            auto reserved =
                motion_detail::executeReservedDrivenPreparation(step.target.controller,
                                                                step.dynamics->preparation,
                                                                step.dynamics->settings,
                                                                step.dynamics->observed,
                                                                *step.target.reservationExecution,
                                                                step.deltaTime,
                                                                origin);
            prepared.reservation = reserved.reservation;
            prepared.driven = std::move(reserved.driven);
        } else {
            prepared.driven = step.dynamics->preparation.prepare(step.target.controller,
                                                                 step.dynamics->settings,
                                                                 step.dynamics->observed,
                                                                 step.deltaTime,
                                                                 origin);
        }
        movement = prepared.driven->movement;
        if (prepared.driven->status != NavigationDrivenStatus::parked)
            movement.reachedPathEnd = false;
        prepared.driven->movement = movement;
        if (step.drivenReceipt && movement.valid && origin) {
            // Snapshot the actual prepared segment, including reserved holds and
            // host parking. Cursor completion below may clear this controller;
            // modelSteps is work accounting, never certificate provenance.
            prepared.receipt = NavigationDrivenStepReceipt{*origin, preparedStamp};
        }
    } else if (step.target.reservationExecution) {
        const auto reserved = executeReservedMovement(
            step.target.controller,
            *step.target.reservationExecution,
            step.state,
            step.deltaTime,
            step.target.plan && step.target.plan->departure(step.target.segmentIndex));
        prepared.reservation = reserved.reservation;
        movement = reserved.movement;
    } else {
        movement = step.target.controller.update(step.state, step.deltaTime);
    }
    return prepared;
}
void NavigationService::Implementation::MovementStep::publishMovement(
    PreparedMovement&& prepared) noexcept {
    static_assert(std::is_nothrow_move_assignable_v<decltype(step.driven)>);
    static_assert(std::is_nothrow_move_assignable_v<std::optional<NavigationDrivenStepReceipt>>);
    if (prepared.reservation)
        step.target.reservationResult = prepared.reservation;
    step.driven = std::move(prepared.driven);
    if (step.drivenReceipt)
        *step.drivenReceipt = std::move(prepared.receipt);
}
MovementCommand NavigationService::Implementation::MovementStep::computeMovement() {
    auto prepared = prepareMovement();
    const auto movement = prepared.movement;
    publishMovement(std::move(prepared));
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

} // namespace rgn
