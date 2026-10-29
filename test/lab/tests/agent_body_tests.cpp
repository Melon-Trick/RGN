#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::test_lab;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

bool sameState(const PhysicsState& a, const PhysicsState& b) {
    return a.position == b.position && a.velocity == b.velocity
           && a.obstaclePosition == b.obstaclePosition && a.active == b.active
           && a.terrainContacts == b.terrainContacts && a.obstacleContacts == b.obstacleContacts;
}

Scenario fixture(float scale, float halfHeight) {
    Scenario scenario;
    scenario.name = "physical-agent-body-contract";
    scenario.timeStep = 1.F / 64;
    scenario.terrain.resolution = 17;
    scenario.terrain.cellSize = scale;
    scenario.terrain.amplitude = 0;
    scenario.agent.radius = .25F * scale;
    scenario.agent.halfHeight = halfHeight * scale;
    scenario.agent.gravityFactor = 1;
    scenario.agent.maximumAcceleration = 32 * scale;
    scenario.obstacle.center = Vec3{6, 6, 0} * scale;
    scenario.obstacle.halfExtents = Vec3{.25F, .25F, .5F} * scale;
    scenario.obstacle.travelDistance = 0;
    return scenario;
}

void rejectsNonfiniteAgentValues() {
    constexpr float AgentSettings::* fields[]{&AgentSettings::radius,
                                              &AgentSettings::halfHeight,
                                              &AgentSettings::mass,
                                              &AgentSettings::maximumSpeed,
                                              &AgentSettings::maximumAcceleration,
                                              &AgentSettings::goalTolerance};
    auto original = fixture(1, .5F);
    const Terrain terrain{original};
    PhysicsWorld world;
    require(world.initialize(terrain, original, {0, 0, 3}), "valid original body initialized");
    const auto before = world.state();
    std::size_t count{};
    for (auto field : fields)
        for (float value : {std::numeric_limits<float>::infinity(),
                            -std::numeric_limits<float>::infinity(),
                            std::numeric_limits<float>::quiet_NaN()}) {
            auto invalid = original;
            invalid.agent.*field = value;
            require(!invalid.agent.valid() && !invalid.valid(),
                    "nonfinite agent values must refuse before entering the physical backend");
            require(!world.initialize(terrain, invalid, {0, 0, 3}),
                    "invalid replacement cannot initialize a physical body");
            require(sameState(before, world.state()),
                    "refused body inputs retain the existing physical observation");
            ++count;
        }
    std::cout << "nonfinite_agent_refusals=" << count << '\n';
}

void settles(PhysicsWorld& world, const Scenario& scenario, std::size_t& tick) {
    // A zero velocity servo also brakes gravity: this is not a ballistic fall.
    // Use the scenario's existing caller-owned horizon, not a second hidden cap.
    for (; tick < scenario.maximumSteps && world.state().active; ++tick)
        require(world.step({}, static_cast<float>(tick) * scenario.timeStep, scenario.timeStep),
                "physical settling step succeeds");
    const auto actual = world.state();
    std::cout << "body_settle scale=" << scenario.terrain.cellSize
              << " half_height=" << scenario.agent.halfHeight << " tick=" << tick
              << " p=" << actual.position.x << ',' << actual.position.y << ',' << actual.position.z
              << " v=" << actual.velocity.x << ',' << actual.velocity.y << ',' << actual.velocity.z
              << " active=" << actual.active << " floor_contacts=" << actual.terrainContacts
              << " obstacle_contacts=" << actual.obstacleContacts << '\n';
    require(actual.finite() && !actual.active && actual.velocity == Vec3{}
                && actual.terrainContacts > 0 && actual.obstacleContacts == 0,
            "the real body settles asleep with floor contacts, not an overwritten velocity");
    const auto expected = scenario.agent.radius + scenario.agent.halfHeight;
    require(std::abs(actual.position.z - expected) <= .05F * scenario.terrain.cellSize,
            "physical support matches the sphere/capsule extent");
}

void refusesStepWithoutMoving(PhysicsWorld& world) {
    const auto before = world.state();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    require(!world.step({nan, 0, 0}, 0, 1.F / 64) && !world.step({}, 0, 0) && !world.step({}, 0, -1)
                && !world.step({}, nan, 1.F / 64),
            "invalid commands and intervals refuse before advancing a body");
    require(sameState(before, world.state()), "preflight failure cannot replace the observation");
}

void bodyJourney(float scale, float halfHeight, Vec3 axis) {
    const auto scenario = fixture(scale, halfHeight);
    require(scenario.valid(), "zero cylindrical half-height is a supported compact body");
    const Terrain terrain{scenario};
    PhysicsWorld world;
    const Vec3 initial{0, 0, scenario.agent.radius + scenario.agent.halfHeight + scale};
    require(world.initialize(terrain, scenario, initial), "physical sphere/capsule initialized");
    require(world.allowSleeping(true), "solver-owned sleep explicitly authorized");
    std::size_t tick{};
    settles(world, scenario, tick);
    const auto resting = world.state();
    refusesStepWithoutMoving(world);
    const auto requested = axis * (.5F * scale);
    for (std::size_t i = 0; i < 8; ++i, ++tick)
        require(
            world.step(requested, static_cast<float>(tick) * scenario.timeStep, scenario.timeStep),
            "explicit nonzero actuation wakes the physical body");
    const auto moving = world.state();
    require(moving.active && dot(moving.position - resting.position, axis) > 0,
            "sphere/capsule physically moves in the requested direction");
    require(resting.position != moving.position && resting.velocity == Vec3{},
            "the retained value observation remains an immutable earlier snapshot");
    settles(world, scenario, tick);
    const auto stable = world.state();
    for (std::size_t i = 0; i < 32; ++i, ++tick) {
        require(world.step({}, static_cast<float>(tick) * scenario.timeStep, scenario.timeStep),
                "sleeping physical body accepts stationary observation intervals");
        require(sameState(stable, world.state()), "stationary hold preserves actual body rest");
    }
}
} // namespace

int main() {
    try {
        rejectsNonfiniteAgentValues();
        std::size_t variants{};
        for (float scale : {.5F, 1.F, 2.F})
            for (float halfHeight : {0.F, .5F, 1.F})
                for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, -1, 0}}) {
                    bodyJourney(scale, halfHeight, axis);
                    ++variants;
                }
        std::cout << "physical_body_variants=" << variants << " holds=" << variants * 32
                  << " invalid_step_refusals=" << variants * 4 << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
