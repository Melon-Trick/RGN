#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

#include <bts_editor/action_session.h>
#include <bts_editor/actor_dynamics.h>
#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>

namespace bts_editor {
using namespace beyond_the_stars;

// Produces commands and behavior transitions in input order; positions remain unpublished.
bool Runner::prepareActorCommands(const Document& document) {
    for (std::size_t index = 0; index < actors_.size(); ++index) {
        auto& actor = actors_[index];
        const auto& definition = document.actors[index];
        actor.actionPosition.reset();
        actor.actionState.reset();
        actor.proposedDynamics.reset();
        if (!actor.arrived)
            actor.actionSupport.reset();
        actor.landed = false;
        if (actor.arrived && actor.runnable) {
            if (advanceBehavior(actor, definition, document) && !reserveLeg(index, document))
                return false;
        }
        if (halted_)
            return false;
        if (!actor.runnable || actor.arrived) {
            if (actor.reservation && actor.model)
                actor.preferred = {};
            static_cast<void>(avoidance_->setPreferredVelocity(actor.avoidanceId, {}));
            continue;
        }
        reconsiderTraffic(actor, definition, document);
        const auto observation = actor.observedMovement();
        MovementCommand command;
        if (actor.actions) {
            ActionFrame frame;
            if (actor.reservation && seconds < actor.actionReservationStart) {
                frame = actor.actions->wait(observation);
            } else if (actor.model) {
                frame = actor.actions->drive(actor.drivenForecast(definition), timeStep);
            } else {
                frame = actor.actions->step(
                    actor.position, actor.velocity, actor.acceleration, timeStep);
            }
            if (actor.reservation) {
                actor.actionState = frame.dynamics ? std::optional{frame.dynamics->movementState()}
                                                   : frame.apply(observation, timeStep);
                if (!actor.actionState)
                    return failReservation(index, "action_step_invalid", "Pas d'action invalide");
                actor.reservationResult = reservations_->checkStep(
                    actor.reservation->revision,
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
                actor.proposedDynamics = DynamicsFrame{
                    frame.dynamics->motion, frame.dynamics->control, frame.modelSteps};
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
        } else if (actor.reservation && actor.model) {
            const auto physical = actor.drivenForecast(definition);
            const auto step = executeReservedDrivenMovement(actor.controller,
                                                            *actor.model,
                                                            physical.settings,
                                                            physical.observed,
                                                            *actor.reservation,
                                                            timeStep);
            actor.reservationResult = step.reservation;
            if (step.reservation.status == ReservationStatus::success) {
                command = step.driven.movement;
                actor.proposedDynamics = DynamicsFrame{
                    step.driven.next.motion, step.driven.next.control, step.driven.modelSteps};
            }
        } else if (actor.reservation) {
            const auto step = executeReservedMovement(
                actor.controller, *actor.reservation, observation, timeStep);
            command = step.movement;
            actor.reservationResult = step.reservation;
        } else
            command = actor.controller.update(observation, timeStep);
        if (!command.valid) {
            actor.status = actor.reservation ? "Pas hors reservation" : "Commande invalide";
            actor.runnable = false;
            actor.preferred = {};
            halted_ = true;
            message = "Commande invalide : reset necessaire";
            report_.agents[index].navigation = RunVerdict::failed;
            fail(index, "invalid_command", actor.status, actor.position);
            report_.stopped = true;
            return false;
        } else {
            actor.preferred = command.desiredVelocity;
            actor.movement = command;
            actor.arrived =
                command.reachedPathEnd
                && (actor.model || actor.actions || actor.reservation
                    || (command.desiredVelocity == Vec3{} && command.desiredAcceleration == Vec3{}
                        && actor.velocity == Vec3{}))
                && (!actor.model
                    || (actor.velocity.lengthSquared() <= 1.e-6F
                        && actor.dynamics.motion.state.angularVelocity.lengthSquared() <= 1.e-6F));
            if (actor.arrived) {
                ++actor.completedLegs;
                actor.completedCycles = actor.completedLegs / actor.targets.size();
                actor.waitRemaining = definition.behavior.pauseSeconds;
                if (!definition.behavior.repeats()
                    || (definition.behavior.cycles > 0
                        && actor.completedCycles
                               >= static_cast<std::size_t>(definition.behavior.cycles))) {
                    if (!parkActor(actor, definition)) {
                        halted_ = true;
                        return false;
                    }
                }
            }
            if (!actor.actionPosition)
                actor.status = actor.arrived ? "Arrive" : "En mouvement";
            if (!actor.arrived
                && actor.controller.progress().status == NavigationProgressStatus::stalled)
                actor.status = "Bloque : progression nulle";
        }
        if (!avoidance_->setPreferredVelocity(
                actor.avoidanceId,
                actor.arrived && (actor.parked || actor.waitRemaining > 0) ? Vec3{}
                                                                           : actor.preferred))
            return false;
    }
    return true;
}
} // namespace bts_editor
