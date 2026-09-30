#include <bts_editor/actors/runtime/motion_publication.h>

#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/motion/avoidance/physical_avoidance.h"
#include "bts_editor/actors/runtime/actor_state.h"

namespace bts_editor {
using namespace beyond_the_stars;
namespace {
void applyPose(ActorState& actor,
               const ILocalAvoidance& avoidance,
               const IPhysicalAvoidance& physicalAvoidance,
               float timeStep) {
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
            actor.reservation ? actor.preferred : *avoidance.velocity(actor.avoidanceId);
        actor.position += actor.velocity * timeStep;
    }
}
void publishMetadata(ActorState& actor, Vec3 previousVelocity, float timeStep) {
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
} // namespace
bool publishActorMotion(ActorState& actor,
                        ILocalAvoidance& avoidance,
                        const IPhysicalAvoidance& physicalAvoidance,
                        float timeStep) {
    const auto previousVelocity = actor.velocity;
    applyPose(actor, avoidance, physicalAvoidance, timeStep);
    if (!avoidance.setPosition(actor.avoidanceId, actor.position + actor.avoidanceOffset))
        return false;
    publishMetadata(actor, previousVelocity, timeStep);
    return true;
}
} // namespace bts_editor
