#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <optional>

#include <rgn_editor/actors/runtime/motion_publication.h>

#include "rgn/motion/avoidance/local_avoidance.h"
#include "rgn/motion/avoidance/physical_avoidance.h"
#include "rgn_editor/actors/runtime/actor_state.h"

namespace rgn_editor {
using namespace rgn;

std::optional<ActorPoseCandidate> selectActorPose(const ActorState& actor,
                                                  const std::optional<MovementState>& physical,
                                                  const std::optional<rgn::Vec3>& solverVelocity,
                                                  float timeStep) noexcept {
    // Fixed-size pose alternatives: O(1) time and auxiliary space, no allocation,
    // retained state or callbacks. This corrects source authority, not asymptotic
    // cost. Solver queries, support certification, synchronization and trail
    // allocation/reclamation keep their separate contracts and costs.
    if (actor.proposedDynamics)
        return ActorPoseCandidate{actor.proposedDynamics->motion.state.transform.translation,
                                  actor.proposedDynamics->motion.state.linearVelocity};
    if (actor.actionState)
        return ActorPoseCandidate{actor.actionState->position, actor.actionState->velocity};
    if (actor.actionPosition)
        return ActorPoseCandidate{*actor.actionPosition,
                                  (*actor.actionPosition - actor.position) / timeStep};
    if (physical && !actor.reservation)
        return ActorPoseCandidate{physical->position, physical->velocity};
    const auto velocity = actor.reservation ? std::optional{actor.preferred} : solverVelocity;
    if (!velocity)
        return std::nullopt;
    return ActorPoseCandidate{actor.position + *velocity * timeStep, *velocity};
}
namespace {
bool applyPose(ActorState& actor,
               const ILocalAvoidance& avoidance,
               const IPhysicalAvoidance& physicalAvoidance,
               float timeStep) {
    const bool authored = actor.proposedDynamics || actor.actionState || actor.actionPosition;
    const auto physical = !authored && !actor.reservation
                              ? physicalAvoidance.motionState(actor.avoidanceId)
                              : std::nullopt;
    const auto velocity = !authored && !actor.reservation && !physical
                              ? avoidance.velocity(actor.avoidanceId)
                              : std::nullopt;
    const auto pose = selectActorPose(actor, physical, velocity, timeStep);
    if (!pose)
        return false;
    if (actor.actionState)
        actor.physicalSupport = actor.actionState->support;
    if (actor.proposedDynamics)
        actor.dynamics = *actor.proposedDynamics;
    actor.position = pose->position;
    actor.velocity = pose->velocity;
    return true;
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
    if (!applyPose(actor, avoidance, physicalAvoidance, timeStep))
        return false;
    if (!avoidance.setPosition(actor.avoidanceId, actor.position + actor.avoidanceOffset))
        return false;
    publishMetadata(actor, previousVelocity, timeStep);
    return true;
}
} // namespace rgn_editor
