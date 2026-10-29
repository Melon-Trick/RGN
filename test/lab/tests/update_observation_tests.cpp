#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

// Jolt requires its prelude before its narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Real.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
using JPH::EPhysicsUpdateError;

struct UpdateWitness {
    PhysicsState actual;
    EPhysicsUpdateError injected{EPhysicsUpdateError::None};
    EPhysicsUpdateError backend{EPhysicsUpdateError::None};
    std::size_t calls{};
    bool terrainContact{};
};

// Synchronous, single-world test owner, read only after the real update has joined
// its jobs. No hook, alternate backend or fault setting enters the shipped Lab.
UpdateWitness witness;

constexpr EPhysicsUpdateError combinedFlags(EPhysicsUpdateError first, EPhysicsUpdateError second) {
    // Jolt documents this fixed-uint32 enum as a bit field, including combined
    // errors. Preserve that representation without the vendor operator's enum
    // cast, which clang-analyzer incorrectly diagnoses for combinations 6/7.
    return std::bit_cast<EPhysicsUpdateError>(static_cast<std::uint32_t>(first)
                                              | static_cast<std::uint32_t>(second));
}

Vec3 navigationPosition(JPH::RVec3Arg value) {
    return {static_cast<float>(value.GetX()), static_cast<float>(value.GetZ()), static_cast<float>(value.GetY())};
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
            witness.actual.position = navigationPosition(bodies.GetPosition(id));
            witness.actual.velocity = navigationPosition(bodies.GetLinearVelocity(id));
            witness.actual.active = bodies.IsActive(id);
            break;
        case JPH::EMotionType::Kinematic:
            witness.actual.obstaclePosition = navigationPosition(bodies.GetPosition(id));
            break;
        case JPH::EMotionType::Static:
            terrain = id;
            break;
        }
    }
    witness.terrainContact = physics.WereBodiesInContact(agent, terrain);
}

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

bool sameState(const PhysicsState& a, const PhysicsState& b) {
    return a.position == b.position && a.velocity == b.velocity && a.active == b.active
           && a.obstaclePosition == b.obstaclePosition && a.terrainContacts == b.terrainContacts
           && a.obstacleContacts == b.obstacleContacts;
}

bool observedBackend(const PhysicsState& observed) {
    return observed.position == witness.actual.position && observed.velocity == witness.actual.velocity
           && observed.active == witness.actual.active
           && observed.obstaclePosition == witness.actual.obstaclePosition && observed.finite()
           && (!witness.terrainContact || observed.terrainContacts > 0);
}

struct Audit {
    std::size_t variants{};
    std::size_t failures{};
    std::size_t mismatches{};
    std::size_t preflightRefusals{};
    std::size_t commandDifferences{};
};

void journey(Audit& audit, float scale, float halfHeight, Vec3 axis, float interval, EPhysicsUpdateError error) {
    Scenario scenario;
    scenario.name = "physical-update-observation";
    scenario.timeStep = interval;
    scenario.terrain.resolution = 17;
    scenario.terrain.cellSize = scale;
    scenario.terrain.amplitude = 0;
    scenario.agent.radius = .25F * scale;
    scenario.agent.halfHeight = halfHeight * scale;
    scenario.agent.gravityFactor = 1;
    scenario.agent.maximumAcceleration = 32 * scale;
    scenario.obstacle.center = Vec3{6, 0, 0} * scale;
    scenario.obstacle.halfExtents = Vec3{.25F, .25F, .5F} * scale;
    scenario.obstacle.travelAxis = axis;
    scenario.obstacle.travelDistance = 2 * scale;
    const Terrain terrain{scenario};
    PhysicsWorld world;
    require(world.initialize(terrain, scenario, {0, 0, scenario.agent.radius + scenario.agent.halfHeight}),
            "physical update witness initialized");
    witness = {};
    witness.injected = error;
    const bool advanced = world.step(axis * scale, .375F, scenario.timeStep);
    require(witness.calls == 1 && witness.backend == EPhysicsUpdateError::None,
            "exactly one real successful Jolt update precedes fault delivery");
    require(advanced == (error == EPhysicsUpdateError::None), "host preserves the delivered update status");
    const auto observed = world.state();
    audit.mismatches += !observedBackend(observed);
    audit.commandDifferences += sampleObstaclePosition(terrain, scenario.obstacle, .375F + scenario.timeStep)
                                != witness.actual.obstaclePosition;
    audit.failures += !advanced;
    if (!advanced)
        require(!world.error().empty(), "late failure retains its diagnostic");
    require(!world.step({std::numeric_limits<float>::quiet_NaN(), 0, 0}, 0, scenario.timeStep)
                && !world.step({}, 0, 0),
            "preflight refusals do not advance the backend");
    require(witness.calls == 1 && sameState(observed, world.state()), "preflight preserves the latest physical state");
    audit.preflightRefusals += 2;
    // A second advance is an explicit caller request, never an internal retry.
    witness.injected = EPhysicsUpdateError::None;
    require(world.step(axis * scale, .375F + scenario.timeStep, scenario.timeStep), "explicit next update succeeds");
    require(witness.calls == 2, "one explicit request produces one update without replay or refund");
    audit.mismatches += !observedBackend(world.state());
    ++audit.variants;
}
} // namespace

// GNU/Itanium link ABI: this symbol is PhysicsSystem::Update(float,int,
// TempAllocator*,JobSystem*). --wrap applies to this executable only. Call the
// real library first, capture independent body observations, then OR the requested
// status bits; real backend failures are never masked. No source/library patch.
extern "C" JPH::EPhysicsUpdateError realUpdate(JPH::PhysicsSystem*, float, int, JPH::TempAllocator*, JPH::JobSystem*)
    asm("__real_" RGN_LAB_UPDATE_SYMBOL);
extern "C" JPH::EPhysicsUpdateError witnessedUpdate(JPH::PhysicsSystem*, float, int, JPH::TempAllocator*, JPH::JobSystem*)
    asm("__wrap_" RGN_LAB_UPDATE_SYMBOL);

extern "C" JPH::EPhysicsUpdateError witnessedUpdate(JPH::PhysicsSystem* physics,
                                                   float deltaTime,
                                                   int collisionSteps,
                                                   JPH::TempAllocator* allocator,
                                                   JPH::JobSystem* jobs) {
    witness.backend = realUpdate(physics, deltaTime, collisionSteps, allocator, jobs);
    observeBackend(*physics);
    ++witness.calls;
    return combinedFlags(witness.backend, witness.injected);
}

int main() {
    try {
        constexpr auto manifold = EPhysicsUpdateError::ManifoldCacheFull;
        constexpr auto pairs = EPhysicsUpdateError::BodyPairCacheFull;
        constexpr auto contacts = EPhysicsUpdateError::ContactConstraintsFull;
        const std::array errors{EPhysicsUpdateError::None, manifold, pairs, contacts, combinedFlags(manifold, pairs),
                                combinedFlags(manifold, contacts), combinedFlags(pairs, contacts),
                                combinedFlags(combinedFlags(manifold, pairs), contacts)};
        Audit audit;
        for (const auto error : errors)
            for (const float scale : {.5F, 1.F, 2.F})
                for (const float halfHeight : {0.F, .5F})
                    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, -1, 0}})
                        for (const float interval : {1.F / 60, 1.F / 120, 1.F / 64})
                            journey(audit, scale, halfHeight, axis, interval, error);
        std::cout << "update_variants=" << audit.variants << " late_failures=" << audit.failures
                  << " observation_mismatches=" << audit.mismatches
                  << " preflight_refusals=" << audit.preflightRefusals
                  << " command_differences=" << audit.commandDifferences << '\n';
        require(audit.variants == 288 && audit.failures == 252 && audit.preflightRefusals == 576,
                "all status/body/scale/direction variants executed");
        require(audit.mismatches == 0, "every completed update publishes actual body observations, even on error");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
