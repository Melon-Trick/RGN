#include <beyond_the_stars/motion/avoidance/physical_avoidance.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>

#include <bts_editor/actor_dynamics.h>
#include <bts_editor/document.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/timing.h>

namespace bts_editor {
using namespace beyond_the_stars;

// Avoidance has committed its own certified step. A later refusal halts the
// Runner and requires reset; it never publishes a partial actor-position frame here.
bool Runner::certifyActorFrame(const Document& document,
                               const IPhysicalAvoidance& physicalAvoidance,
                               std::chrono::steady_clock::time_point started) {
    // Validate the entire candidate frame before publishing any actor position.
    // A rejected step halts the session: ORCA state must be reset before resuming.
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        const auto velocity = actor.reservation ? std::optional<Vec3>{actor.preferred}
                                                : avoidance_->velocity(actor.avoidanceId);
        if (!velocity)
            return false;
        // Motion certifies feet + velocity * dt. Integrating at the body's centre
        // and subtracting its offset can round to a different unsupported point.
        const auto physical = physicalAvoidance.motionState(actor.avoidanceId);
        const auto next =
            actor.proposedDynamics
                ? actor.proposedDynamics->motion.state.transform.translation
                : actor.actionPosition.value_or(physical ? physical->position
                                                         : actor.position + *velocity * timeStep);
        const auto* plan = actor.actions ? (actor.actionSupport ? &*actor.actionSupport : nullptr)
                                         : actor.controller.motionPlan();
        const auto* constraint = plan ? plan->constraint() : nullptr;
        if (!actor.actionPosition
            && (!constraint
                || !constraint->permitsSegment(actor.position, next, plan->clearanceRadius()))) {
            for (auto& stopped : actors_)
                if (!stopped.model)
                    stopped.velocity = {};
            actor.status = "Arret : sortie du support";
            ++blockedSteps;
            halted_ = true;
            message = "Pas refuse hors support : reset necessaire";
            const auto index = static_cast<std::size_t>(&actor - actors_.data());
            report_.agents[index].navigation = RunVerdict::failed;
            fail(index, "support_exit", actor.status, next);
            report_.stopped = true;
            stepMs = elapsedMilliseconds(started);
            return false;
        }
    }
    return validateDrivenBodies(document);
}
// Keep publication order, host synchronization, terminal policy and trail sampling together.
bool Runner::commitActorFrame(const IPhysicalAvoidance& physicalAvoidance) {
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        const auto previousVelocity = actor.velocity;
        if (actor.actionState)
            actor.physicalSupport = actor.actionState->support;
        if (actor.proposedDynamics) {
            actor.dynamics = *actor.proposedDynamics;
            actor.position = actor.dynamics.motion.state.transform.translation;
            actor.velocity = actor.dynamics.motion.state.linearVelocity;
        } else if (actor.actionState) {
            actor.position = actor.actionState->position;
            actor.velocity = actor.actionState->velocity;
        } else if (actor.actionPosition) {
            actor.velocity = (*actor.actionPosition - actor.position) / timeStep;
            actor.position = *actor.actionPosition;
        } else if (const auto physical = physicalAvoidance.motionState(actor.avoidanceId);
                   physical && !actor.reservation) {
            actor.position = physical->position;
            actor.velocity = physical->velocity;
        } else {
            actor.velocity =
                actor.reservation ? actor.preferred : *avoidance_->velocity(actor.avoidanceId);
            actor.position += actor.velocity * timeStep;
        }
        if (!avoidance_->setPosition(actor.avoidanceId, actor.position + actor.avoidanceOffset))
            return false;
        actor.proposedDynamics.reset();
        actor.acceleration = actor.actionState ? actor.actionState->acceleration
                             : actor.reservation && !actor.model
                                 ? actor.movement.desiredAcceleration
                                 : (actor.velocity - previousVelocity) / timeStep;
        if (actor.reservation && !actor.model) {
            actor.dynamics.motion.state.transform.forward =
                actor.actionState ? actor.actionState->forward : actor.movement.desiredForward;
            actor.dynamics.motion.state.transform.up =
                actor.actionState ? actor.actionState->up : actor.movement.desiredUp;
        }
        if (actor.arrived && (actor.parked || actor.waitRemaining > 0))
            actor.acceleration = {};
        // The kinematic action ends at a held landing, with no retained airborne
        // velocity/acceleration for the following ground segment. This is a host
        // landing policy, not a simulated contact impulse.
        if (actor.landed && !actor.model)
            actor.velocity = actor.acceleration = {};
        if (actor.trail.size() < 10'000)
            actor.trail.push_back(actor.position);
    }
    return true;
}
} // namespace bts_editor
