#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <memory>
#include <optional>

#include <bts_editor/actors/dynamics.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/document.h>

#include "bts_editor/actors/definition.h"
#include "bts_editor/actors/runtime/actor_state.h"

namespace bts_editor {
using namespace beyond_the_stars;

namespace {
MovementCommand prepareMovementCommand(ActorState& actor,
                                       const ActorDefinition& definition,
                                       const MovementState& observation,
                                       float timeStep) {
    MovementCommand command;
    if (actor.reservation && actor.model) {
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
        const auto step =
            executeReservedMovement(actor.controller, *actor.reservation, observation, timeStep);
        command = step.movement;
        actor.reservationResult = step.reservation;
    } else
        command = actor.controller.update(observation, timeStep);
    return command;
}
} // namespace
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
            static_cast<void>(
                avoidanceRuntime_->solver().setPreferredVelocity(actor.avoidanceId, {}));
            continue;
        }
        reconsiderTraffic(actor, definition, document);
        const auto observation = actor.observedMovement();
        MovementCommand command;
        if (actor.actions) {
            if (!prepareActionCommand(index, definition, observation, command))
                return false;
        } else
            command = prepareMovementCommand(actor, definition, observation, timeStep);
        if (!acceptActorCommand(index, definition, command))
            return false;
    }
    return true;
}
} // namespace bts_editor
