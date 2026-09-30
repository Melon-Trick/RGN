#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

#include <bts_editor/action_session.h>
#include <bts_editor/actors/dynamics.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>

namespace bts_editor {
using namespace beyond_the_stars;

// Consume one action-session frame, then admit its actual reserved step before
// exposing the proposal to command acceptance. Action failure publication stays here.
bool Runner::prepareActionCommand(std::size_t index,
                                  const ActorDefinition& definition,
                                  const MovementState& observation,
                                  MovementCommand& command) {
    auto& actor = actors_[index];
    ActionFrame frame;
    if (actor.reservation && seconds < actor.actionReservationStart) {
        frame = actor.actions->wait(observation);
    } else if (actor.model) {
        frame = actor.actions->drive(actor.drivenForecast(definition), timeStep);
    } else {
        frame = actor.actions->step(actor.position, actor.velocity, actor.acceleration, timeStep);
    }
    if (actor.reservation) {
        actor.actionState = frame.dynamics ? std::optional{frame.dynamics->movementState()}
                                           : frame.apply(observation, timeStep);
        if (!actor.actionState)
            return failReservation(index, "action_step_invalid", "Pas d'action invalide");
        actor.reservationResult =
            reservations_->checkStep(actor.reservation->revision,
                                     actor.reservation->identity,
                                     actor.reservation->radius,
                                     {actor.position + actor.reservation->centerOffset, seconds},
                                     {actor.actionState->position + actor.reservation->centerOffset,
                                      seconds + static_cast<double>(timeStep)});
        if (actor.reservationResult.status != ReservationStatus::success)
            return failReservation(
                index, "action_reservation_deviation", "Action hors reservation");
    }
    if (frame.dynamics) {
        actor.proposedDynamics =
            DynamicsFrame{frame.dynamics->motion, frame.dynamics->control, frame.modelSteps};
        actor.actionState = frame.dynamics->movementState();
    }
    command = frame.movement;
    actor.actionPosition = frame.position;
    actor.actionSupport = std::move(frame.support);
    actor.landed = frame.landed;
    if (!frame.failure.empty()) {
        actor.runnable = false;
        actor.status = frame.message;
        report_.agents[index].navigation = RunVerdict::failed;
        fail(index, frame.failure, frame.message, actor.position);
        halted_ = true;
        return false;
    }
    if (frame.position)
        actor.status = frame.message;
    return true;
}
} // namespace bts_editor
