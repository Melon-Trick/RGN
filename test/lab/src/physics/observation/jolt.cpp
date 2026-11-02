#include "jolt.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "../context.h"
#include "../jolt_context.h"
#include "../jolt_coordinates.h"
#include "cohort.h"

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::physics_detail {
namespace {
PhysicsBranchFailure lockedBodyStatus(const JPH::BodyLockRead& lock) {
    if (!lock.Succeeded())
        return PhysicsBranchFailure::invalidSource;
    const auto& body = lock.GetBody();
    return body.IsRigidBody() && body.IsDynamic() ? PhysicsBranchFailure::none
                                                  : PhysicsBranchFailure::unsupportedSource;
}
PhysicsActuationObservation actuationOf(const JPH::Body& body,
                                        const JPH::PhysicsSystem& physics,
                                        const JoltBodyObservationBinding& binding) {
    const auto* motion = body.GetMotionProperties();
    return PhysicsActuationObservation{fromPhysicsVector(body.GetLinearVelocity()),
                                       fromPhysicsVector(physics.GetGravity()),
                                       motion->GetGravityFactor(),
                                       motion->GetLinearDamping(),
                                       motion->GetInverseMass(),
                                       motion->GetMaxLinearVelocity(),
                                       binding.actuatorMass,
                                       binding.maximumAcceleration,
                                       fromPhysicsVector(motion->GetAccumulatedForce())};
}
} // namespace
std::optional<PhysicsActuationObservation>
readJoltActuationObservation(const JPH::PhysicsSystem& physics,
                             const JoltBodyObservationBinding& binding) {
    if (binding.body.IsInvalid())
        return std::nullopt;
    const JPH::BodyLockRead lock(physics.GetBodyLockInterface(), binding.body);
    if (lockedBodyStatus(lock) != PhysicsBranchFailure::none)
        return std::nullopt;
    return actuationOf(lock.GetBody(), physics, binding);
}
PhysicsBodyObservationRead readJoltBodyObservation(const JPH::PhysicsSystem& physics,
                                                   const JoltBodyObservationBinding& binding) {
    if (binding.body.IsInvalid())
        return PhysicsBranchFailure::invalidSource;
    const JPH::BodyLockRead lock(physics.GetBodyLockInterface(), binding.body);
    const auto status = lockedBodyStatus(lock);
    if (status != PhysicsBranchFailure::none)
        return status;
    const auto& body = lock.GetBody();
    const auto actuator = actuationOf(body, physics, binding);
    return PhysicsBodyObservation{
        static_cast<std::uint64_t>(binding.body.GetIndexAndSequenceNumber()),
        fromPhysics(body.GetPosition()),
        actuator,
        body.IsActive()};
}
PhysicsBodyObservationRead JoltCohortObservationSource::bodyAt(std::size_t index) const {
    if (index >= bindings.size())
        return PhysicsBranchFailure::invalidSource;
    return readJoltBodyObservation(context.scene.physics, bindings[index]);
}
void JoltPhysicsContext::readSceneFrame(std::span<const JPH::BodyID> ids,
                                        std::span<Vec3> positions,
                                        std::span<Vec3> velocities,
                                        std::span<bool> active,
                                        std::span<bool> contacts) const {
    // N bodies/P=N*(N-1)/2 pairs: O(N+P) reads, O(1) own stack state;
    // caller owns O(N+P) facts. Jolt locks/traversal/callback and refcount costs
    // remain separate. This ownership extraction claims no CPU/asymptotic gain.
    const auto& physics = scene.physics;
    const auto& bodies = physics.GetBodyInterface();
    for (std::size_t i = 0; i < ids.size(); ++i) {
        positions[i] = fromPhysics(bodies.GetPosition(ids[i]));
        velocities[i] = fromPhysicsVector(bodies.GetLinearVelocity(ids[i]));
        active[i] = bodies.IsActive(ids[i]);
        for (std::size_t j = 0; j < i; ++j)
            contacts[i * (i - 1) / 2 + j] = physics.WereBodiesInContact(ids[i], ids[j]);
    }
}
} // namespace rgn::test_lab::physics_detail
