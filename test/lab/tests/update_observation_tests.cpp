#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include "support/update_witness.h"

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
using EPhysicsUpdateError = rgn::test_lab::support::UpdateError;

auto& witness = rgn::test_lab::support::updateWitness();
using rgn::test_lab::support::combinedFlags;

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
