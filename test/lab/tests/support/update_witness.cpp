#include "update_witness.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>

#include <bit>
#include <cstdint>

#include <Jolt/Math/Real.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::support {
namespace {
UpdateWitness currentWitness;

Vec3 navigationPosition(JPH::RVec3Arg value) {
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
}

void observeBackend(JPH::PhysicsSystem& physics) {
    auto& bodies = physics.GetBodyInterface();
    JPH::BodyIDVector ids;
    physics.GetBodies(ids);
    JPH::BodyID agent;
    JPH::BodyID terrain;
    for (const auto id : ids) {
        switch (bodies.GetMotionType(id)) {
            case JPH::EMotionType::Dynamic:
                agent = id;
                currentWitness.actual.position = navigationPosition(bodies.GetPosition(id));
                currentWitness.actual.velocity = navigationPosition(bodies.GetLinearVelocity(id));
                currentWitness.actual.active = bodies.IsActive(id);
                break;
            case JPH::EMotionType::Kinematic:
                currentWitness.actual.obstaclePosition = navigationPosition(bodies.GetPosition(id));
                break;
            case JPH::EMotionType::Static:
                terrain = id;
                break;
        }
    }
    currentWitness.terrainContact = physics.WereBodiesInContact(agent, terrain);
}

} // namespace

UpdateWitness& updateWitness() noexcept {
    return currentWitness;
}

UpdateError combinedFlags(UpdateError first, UpdateError second) noexcept {
    // Fixed-uint32 Jolt bit field: combined values preserve every bit. Avoid the
    // vendor enum cast falsely diagnosed for6/7 by clang-analyzer.
    return std::bit_cast<UpdateError>(static_cast<std::uint32_t>(first)
                                      | static_cast<std::uint32_t>(second));
}
} // namespace rgn::test_lab::support

using namespace rgn::test_lab::support;

// GNU/Itanium link ABI: this symbol is PhysicsSystem::Update(float,int,
// TempAllocator*,JobSystem*). --wrap applies to this executable only. Call the
// real library first, capture independent body observations, then OR the requested
// status bits; real backend failures are never masked. No source/library patch.
extern "C" UpdateError realUpdate(JPH::PhysicsSystem*,
                                  float,
                                  int,
                                  JPH::TempAllocator*,
                                  JPH::JobSystem*) asm("__real_" RGN_LAB_UPDATE_SYMBOL);
extern "C" UpdateError witnessedUpdate(JPH::PhysicsSystem*,
                                       float,
                                       int,
                                       JPH::TempAllocator*,
                                       JPH::JobSystem*) asm("__wrap_" RGN_LAB_UPDATE_SYMBOL);

extern "C" UpdateError witnessedUpdate(JPH::PhysicsSystem* physics,
                                       float deltaTime,
                                       int collisionSteps,
                                       JPH::TempAllocator* allocator,
                                       JPH::JobSystem* jobs) {
    auto& witness = updateWitness();
    witness.backend = realUpdate(physics, deltaTime, collisionSteps, allocator, jobs);
    rgn::test_lab::support::observeBackend(*physics);
    ++witness.calls;
    if (witness.throwAfterUpdate)
        throw UpdateWitnessError{};
    const auto injected = witness.faultAtCall == 0 || witness.calls == witness.faultAtCall
                              ? witness.injected
                              : UpdateError::None;
    const auto delivered = combinedFlags(witness.backend, injected);
    witness.deliveredFailures += delivered != UpdateError::None;
    return delivered;
}
