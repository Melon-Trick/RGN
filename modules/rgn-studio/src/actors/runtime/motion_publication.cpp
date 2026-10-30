#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <type_traits>

#include <rgn_editor/actors/dynamics.h>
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
    if (actor.proposedMotion)
        return ActorPoseCandidate{actor.proposedMotion->position, actor.proposedMotion->velocity};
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
std::optional<ActorPoseCandidate> observeActorPose(const ActorState& actor,
                                                   const ILocalAvoidance& avoidance,
                                                   const IPhysicalAvoidance& physicalAvoidance,
                                                   float timeStep) {
    // Fixed-size source selection: O(1) host work and local storage. Query only
    // observations needed by that source, avoiding redundant foreign getters;
    // this reduces call constants, not asymptotic cost. No cross-frame cache is
    // retained. Getter callbacks, allocation and retirement keep their own costs;
    // stable serialized inputs and a positive finite step remain preconditions.
    const bool authored = actor.proposedDynamics || actor.proposedMotion || actor.actionPosition;
    const auto physical = !authored && !actor.reservation
                              ? physicalAvoidance.motionState(actor.avoidanceId)
                              : std::nullopt;
    const auto velocity = !authored && !actor.reservation && !physical
                              ? avoidance.velocity(actor.avoidanceId)
                              : std::nullopt;
    return selectActorPose(actor, physical, velocity, timeStep);
}
namespace {
bool validMetadata(const ActorMotionPublication& value) noexcept {
    // Fixed-size observation/control payloads: O(1) time and auxiliary space,
    // without allocation, callbacks or retained caches. Native value contracts
    // own support identities, rigid frames and model/control validity; this gate
    // neither introduces physical limits nor certifies geometry or contact.
    if (!value.acceleration.finite() || !validSupportState(value.support))
        return false;
    if (value.orient && !NavigationTransform{value.pose.position, value.forward, value.up}.valid())
        return false;
    return !value.dynamics || (value.dynamics->motion.valid() && value.dynamics->control.valid());
}
std::optional<ActorMotionPublication> prepareMotion(ActorState& actor,
                                                    const ILocalAvoidance& avoidance,
                                                    const IPhysicalAvoidance& physicalAvoidance,
                                                    float timeStep,
                                                    std::size_t maximumTrailPoints) {
    if (!std::isfinite(timeStep) || timeStep <= 0)
        return std::nullopt;
    const auto pose = observeActorPose(actor, avoidance, physicalAvoidance, timeStep);
    if (!pose || !pose->position.finite() || !pose->velocity.finite())
        return std::nullopt;
    ActorMotionPublication result;
    result.active = true;
    result.pose = *pose;
    result.identity = actor.avoidanceId;
    result.collisionCenter = pose->position + actor.avoidanceOffset;
    if (!result.collisionCenter.finite())
        return std::nullopt;
    result.dynamics = actor.proposedDynamics;
    result.support = actor.proposedMotion ? actor.proposedMotion->support : actor.physicalSupport;
    result.acceleration = actor.proposedMotion ? actor.proposedMotion->acceleration
                          : actor.reservation && !actor.model
                              ? actor.movement.desiredAcceleration
                              : (pose->velocity - actor.velocity) / timeStep;
    result.orient = actor.reservation && !actor.model;
    if (result.orient) {
        result.forward =
            actor.proposedMotion ? actor.proposedMotion->forward : actor.movement.desiredForward;
        result.up = actor.proposedMotion ? actor.proposedMotion->up : actor.movement.desiredUp;
    }
    // Refuse malformed source metadata before a terminal hold could conceal it,
    // before this actor's trace admission and before every solver synchronization.
    if (!validMetadata(result))
        return std::nullopt;
    if (!actor.proposedMotion && actor.arrived && (actor.parked || actor.waitRemaining > 0))
        result.acceleration = {};
    // The kinematic action ends at a held landing, with no retained airborne
    // velocity/acceleration for the following ground segment. This is a host
    // landing policy, not a simulated contact impulse.
    if (actor.landed && !actor.model)
        result.pose.velocity = result.acceleration = {};
    result.appendTrail = actor.trail.size() < maximumTrailPoints;
    if (result.appendTrail && actor.trail.size() == actor.trail.capacity()) {
        // Geometric vector growth, clipped to the public append limit. For G
        // samples appended from empty storage: O(G) total element copies and
        // O(1) amortized append work, excluding allocations. Growing by one on
        // every staged frame would instead copy O(G^2) samples. Capacity doubling
        // is a storage mechanism, not a hidden behavioral limit; the initial one
        // element is the minimum nonempty allocation. Old/new buffers overlap
        // during reserve, before any solver synchronization or actor publication.
        const auto capacity = actor.trail.capacity();
        actor.trail.reserve(
            capacity + std::min(maximumTrailPoints - capacity, std::max(std::size_t{1}, capacity)));
    }
    return result;
}
void applyMotion(ActorState& actor, const ActorMotionPublication& prepared) noexcept {
    static_assert(std::is_nothrow_copy_assignable_v<DynamicsFrame>);
    static_assert(std::is_nothrow_copy_constructible_v<rgn::Vec3>);
    static_assert(std::is_nothrow_destructible_v<DynamicsFrame>);
    static_assert(std::is_trivially_copyable_v<DynamicsFrame>);
    static_assert(std::is_trivially_destructible_v<DynamicsFrame>);
    static_assert(std::is_trivially_copyable_v<rgn::Vec3>);
    if (prepared.dynamics)
        actor.dynamics = *prepared.dynamics;
    else
        actor.dynamics.receipt.reset();
    actor.position = prepared.pose.position;
    actor.velocity = prepared.pose.velocity;
    actor.acceleration = prepared.acceleration;
    actor.physicalSupport = prepared.support;
    if (prepared.orient) {
        actor.dynamics.motion.state.transform.forward = prepared.forward;
        actor.dynamics.motion.state.transform.up = prepared.up;
    }
    actor.proposedDynamics.reset();
    if (prepared.appendTrail) {
        assert(actor.trail.size() < actor.trail.capacity());
        actor.trail.push_back(actor.position);
    }
}
} // namespace
bool publishActorMotion(ActorState& actor,
                        ILocalAvoidance& avoidance,
                        const IPhysicalAvoidance& physicalAvoidance,
                        float timeStep,
                        std::size_t maximumTrailPoints) {
    const auto prepared =
        prepareMotion(actor, avoidance, physicalAvoidance, timeStep, maximumTrailPoints);
    if (!prepared)
        return false;
    if (!avoidance.setPosition(prepared->identity, prepared->collisionCenter))
        return false;
    applyMotion(actor, *prepared);
    return true;
}
ActorPublicationResult publishActorMotionFrame(std::span<ActorState> actors,
                                               std::span<ActorMotionPublication> staging,
                                               ILocalAvoidance& avoidance,
                                               const IPhysicalAvoidance& physical,
                                               float timeStep,
                                               std::size_t maximumTrailPoints) {
    if (staging.size() < actors.size() || !std::isfinite(timeStep) || timeStep <= 0)
        return {};
    // M actor slots, A runnable actors, T existing samples copied on trace growth:
    // O(M+T) preparation work and O(M) caller-retained staging; old/new trace
    // payloads may overlap during reserve. Trace allocator overhead and costs of
    // solver queries/synchronization are separate; this is no global memory/RSS
    // admission claim. Staging is allocated/admitted by the caller and reused.
    // After the last foreign call, commit is O(A), no allocation/callback or
    // retained-owner reclamation: fixed-size copies and preadmitted Vec3 appends.
    // Three passes guarantee every getter observes the same unpublished actors,
    // and every solver callback observes the complete pre-publication frame.
    // This changes publication semantics, not an asymptotic/CPU speedup claim.
    for (std::size_t i = 0; i < actors.size(); ++i) {
        staging[i] = {};
        if (!actors[i].runnable)
            continue;
        const auto prepared =
            prepareMotion(actors[i], avoidance, physical, timeStep, maximumTrailPoints);
        if (!prepared)
            return {ActorPublicationStatus::invalidObservation, i};
        staging[i] = *prepared;
    }
    for (std::size_t i = 0; i < actors.size(); ++i)
        if (staging[i].active
            && !avoidance.setPosition(staging[i].identity, staging[i].collisionCenter))
            return {ActorPublicationStatus::synchronizationFailed, i};
    for (std::size_t i = 0; i < actors.size(); ++i)
        if (staging[i].active)
            applyMotion(actors[i], staging[i]);
    return {ActorPublicationStatus::success, {}};
}
} // namespace rgn_editor
