#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <concepts>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace rgn::test_lab::test::ground {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

// Fixture-only configuration of fresh inputs, BEFORE terrain/Engine/World exist.
// The caller owns setup through this synchronous call. It may change the local
// Scenario but must not retain its references or mutate external navigation.
// Failure propagates before any consumer/physical application, without retry.
// No callback/Scenario view is retained; setup costs belong to its implementation.
template <class Setup>
concept GroundFixtureSetup = requires(const Setup& setup, Scenario& scenario) {
    { setup(scenario) } -> std::same_as<void>;
};

// Borrowed immutable build inputs of THIS fixture, not a second configuration.
// The consumer may build/register its own service provider synchronously. These
// references never outlive the callback; they carry no World or body authority.
struct GroundFixtureSource {
    const Terrain& terrain;
    const GroundBuildSettings& settings;
    Aabb bounds;
};

// Shared physical Ground fixture. All owners outlive the synchronous callback;
// its result must not borrow them.
// This is test-only composition; it changes no public configuration/default.
// The original host scenario, route settings and sleeping permission are preserved.
template <GroundFixtureSetup Setup, class Consumer>
auto withConfiguredSourceFixture(float scale,
                                 bool turn,
                                 bool reverse,
                                 bool barrier,
                                 SmoothingMode smoothing,
                                 const Setup& setup,
                                 Consumer&& consume) {
    const auto point = [&](float x, float y, float z) {
        return Vec3{turn ? y : x, turn ? x : y, z} * scale;
    };
    Scenario scenario;
    scenario.name = "ground-host-contact";
    scenario.timeStep = 1.F / 64;
    scenario.maximumSteps = 2048;
    scenario.terrain.resolution = 17;
    scenario.terrain.cellSize = scale;
    scenario.terrain.amplitude = 0;
    scenario.agent.radius = .25F * scale;
    scenario.agent.halfHeight = .5F * scale;
    scenario.agent.maximumSpeed = 2 * scale;
    scenario.agent.maximumAcceleration = 32 * scale;
    scenario.agent.gravityFactor = scale;
    scenario.agent.start = point(reverse ? 4.F : -4.F, 0, 0);
    scenario.agent.goal = point(reverse ? -4.F : 4.F, 0, 0);
    scenario.obstacle.center = point(6, 6, 0);
    scenario.obstacle.halfExtents = {.25F * scale, .25F * scale, .5F * scale};
    scenario.obstacle.travelDistance = 0;
    if (barrier)
        scenario.terrain.staticBoxes.push_back({point(0, 0, 1), Vec3{1, 1, 1} * scale, {}});
    setup(scenario);
    require(scenario.valid(), "explicit configured Ground fixture inputs");
    const Terrain terrain{scenario};
    require(terrain.valid(), "physical source terrain");
    GroundBuildSettings ground;
    ground.cellSize = .25F * scale;
    ground.cellHeight = .05F * scale;
    ground.agentRadius = scenario.agent.radius;
    ground.agentHeight = 2 * (scenario.agent.halfHeight + scenario.agent.radius);
    ground.minimumRegionSize = 1;
    ground.mergedRegionSize = 4;
    NavigationEngine engine;
    const Aabb bounds{point(-8, -8, -2), point(8, 8, 4)};
    const auto region = engine.buildGround(terrain.geometry(), bounds, ground);
    require(bool(region), "native Ground source built from the physical triangles");
    NavigationAgentSettings settings;
    settings.body = {scenario.agent.radius, ground.agentHeight};
    settings.motion.maximumSpeed = scenario.agent.maximumSpeed;
    settings.motion.maximumAcceleration = scenario.agent.maximumAcceleration;
    settings.motion.maximumDeceleration = scenario.agent.maximumAcceleration;
    settings.motion.maximumJerk = 2048 * scale;
    settings.tracking.arrivalTolerance = .2F * scale;
    settings.tracking.waypointTolerance = .2F * scale;
    settings.tracking.lookAheadDistance = scale;
    settings.tracking.slowdownDistance = scale;
    settings.tracking.motionPlan.maximumSurfaceDeviation = .25F * scale;
    settings.tracking.motionPlan.smoothing.mode = smoothing;
    settings.tracking.motionPlan.smoothing.maximumKnotOffset *= scale;
    settings.tracking.motionPlan.smoothing.preferredClearance *= scale;
    std::cout << "ground_configuration scale=" << scale
              << " smoothing=" << static_cast<unsigned>(smoothing)
              << " knot_offset=" << settings.tracking.motionPlan.smoothing.maximumKnotOffset
              << " preferred_clearance="
              << settings.tracking.motionPlan.smoothing.preferredClearance
              << " maximum_steps=" << scenario.maximumSteps << '\n';
    const auto agent = engine.createAgent(settings);
    require(agent.has_value(), "host-owned Ground agent");
    PhysicsWorld world;
    const Vec3 centerOffset{0, 0, scenario.agent.radius + scenario.agent.halfHeight};
    require(world.initialize(terrain, scenario, scenario.agent.start + centerOffset),
            "physical host initialized");
    require(world.allowSleeping(false) && world.state().active,
            "sleep permission does not immediately stop an active body");
    require(world.allowSleeping(true), "host explicitly permits solver-owned rest");
    return consume(GroundFixtureSource{terrain, ground, bounds},
                   scenario,
                   settings,
                   engine,
                   *agent,
                   world,
                   centerOffset);
}

// Historical consumers keep their six arguments. This static adapter only
// drops the source view; SAME owner/setup/order, no copied defaults, World,
// terrain generation, callback retention or additional validation. O(1) own
// forwarding/stack; consumer/backend/allocation/reclamation costs stay separate.
template <GroundFixtureSetup Setup, class Consumer>
auto withConfiguredFixture(float scale,
                           bool turn,
                           bool reverse,
                           bool barrier,
                           SmoothingMode smoothing,
                           const Setup& setup,
                           Consumer&& consume) {
    return withConfiguredSourceFixture(
        scale,
        turn,
        reverse,
        barrier,
        smoothing,
        setup,
        [&](const GroundFixtureSource&,
            const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) { return consume(scenario, settings, engine, agent, world, offset); });
}

template <class Consumer>
auto withSourceFixture(float scale,
                       bool turn,
                       bool reverse,
                       bool barrier,
                       SmoothingMode smoothing,
                       Consumer&& consume) {
    return withConfiguredSourceFixture(
        scale,
        turn,
        reverse,
        barrier,
        smoothing,
        [](Scenario&) noexcept {},
        std::forward<Consumer>(consume));
}

// Historical composition keeps its inputs/order and selects the identity setup.
// One static no-op callback, no additional owner, runtime setting or allocation.
template <class Consumer>
auto withFixture(float scale,
                 bool turn,
                 bool reverse,
                 bool barrier,
                 SmoothingMode smoothing,
                 Consumer&& consume) {
    return withConfiguredFixture(
        scale,
        turn,
        reverse,
        barrier,
        smoothing,
        [](Scenario&) noexcept {},
        std::forward<Consumer>(consume));
}
} // namespace rgn::test_lab::test::ground
