#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>

#include <cstddef>
#include <memory>

#include <bts_editor/actors/dynamics.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/document.h>

#include "bts_editor/actors/definition.h"

namespace bts_editor {
using namespace beyond_the_stars;

// A valid command updates the actor's terminal policy before publishing its
// preference to avoidance. This phase does not advance the actor's position.
bool Runner::acceptActorCommand(std::size_t index,
                                const ActorDefinition& definition,
                                const MovementCommand& command) {
    auto& actor = actors_[index];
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
    if (!avoidanceRuntime_->solver().setPreferredVelocity(
            actor.avoidanceId,
            actor.arrived && (actor.parked || actor.waitRemaining > 0) ? Vec3{} : actor.preferred))
        return false;
    return true;
}
} // namespace bts_editor
