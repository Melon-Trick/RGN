#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
// The host observation and host step remain separate from native proposals. This
// fixture uses one live body across both requests: no pose reset, velocity rounding,
// cloned Engine or speculative command is used to manufacture an arrival.
struct PhysicalJourney {
    const Scenario& scenario;
    const NavigationAgentSettings& settings;
    NavigationEngine& engine;
    NavigationEngineAgentHandle agent;
    PhysicsWorld& world;
    Vec3 centerOffset;
    std::ofstream& trace;
    Vec3 previousVelocity{};
    std::size_t elapsed{};

    MovementState observation() const {
        const auto actual = world.state();
        MovementState result;
        result.position = actual.position - centerOffset;
        result.velocity = actual.velocity;
        result.acceleration = (actual.velocity - previousVelocity) / scenario.timeStep;
        require(actual.finite() && result.valid(), "the physical observation is valid");
        return result;
    }

    void record(std::size_t leg, const MovementState& state, const NavigationEngineFrame& frame) {
        const auto actual = world.state();
        trace << leg << ',' << elapsed << ',' << state.position.x << ',' << state.position.y << ','
              << state.position.z << ',' << state.velocity.x << ',' << state.velocity.y << ','
              << state.velocity.z << ',' << state.acceleration.x << ',' << state.acceleration.y
              << ',' << state.acceleration.z << ',' << frame.movement.desiredVelocity.x << ','
              << frame.movement.desiredVelocity.y << ',' << frame.movement.desiredVelocity.z << ','
              << static_cast<int>(frame.state) << ',' << actual.active << ','
              << actual.terrainContacts << '\n';
    }

    void advance(Vec3 desiredVelocity) {
        previousVelocity = world.state().velocity;
        require(world.step(desiredVelocity,
                           static_cast<float>(elapsed) * scenario.timeStep,
                           scenario.timeStep),
                "only the physical host advances the body");
        ++elapsed;
    }

    void hold(Vec3 goal, std::size_t leg) {
        // The first zero velocity may have a nonzero backward-difference acceleration
        // from the preceding solver tick. Observe subsequent host steps as well; never
        // replace that measured derivative by the command's acceleration.
        for (std::size_t tick = 0; tick < 32; ++tick) {
            advance({});
            const auto state = observation();
            record(leg, state, engine.status(agent));
            require(distance(state.position, goal) <= settings.tracking.arrivalTolerance,
                    "zero command holds the physical body inside the arrival region");
        }
        const auto resting = world.state();
        require(!resting.active && resting.velocity == Vec3{}
                    && observation().acceleration == Vec3{},
                "the host eventually observes solver-owned sleep and zero derivatives");
        require(resting.terrainContacts > 0, "the physical body actually contacted terrain");
        require(resting.obstacleContacts == 0, "the distant moving body remains separate");
    }

    void travel(Vec3 goal, std::size_t leg) {
        require(bool(engine.navigate(agent, observation().position, goal)),
                "explicit destination admitted from the actual host observation");
        bool woke{};
        for (std::size_t tick = 0; tick < scenario.maximumSteps; ++tick) {
            const auto state = observation();
            const auto frame = engine.update(agent, state, scenario.timeStep);
            record(leg, state, frame);
            if (frame.state == NavigationEngineAgentState::failed)
                throw std::runtime_error("physical Ground journey refused: " + frame.message);
            if (frame.state == NavigationEngineAgentState::succeeded) {
                require(distance(state.position, goal) <= settings.tracking.arrivalTolerance,
                        "arrival is observed, not copied from a native command");
                require(state.velocity == Vec3{}, "physical velocity is zero at arrival");
                require(leg == 0 || woke, "a new destination wakes the resting physical body");
                hold(goal, leg);
                std::cout << "ground_physics_arrival leg=" << leg << " ticks=" << tick
                          << " contacts=" << world.state().terrainContacts << '\n';
                return;
            }
            require(frame.movement.valid, "ordinary Ground command remains valid");
            const bool sleeping = !world.state().active;
            advance(frame.movement.desiredVelocity);
            woke =
                woke
                || (sleeping && world.state().active && frame.movement.desiredVelocity != Vec3{});
        }
        throw std::runtime_error(
            "physical Ground journey did not reach its goal before the fixture limit");
    }
};

void walk(float scale, bool turn, bool reverse, bool barrier, const std::filesystem::path& output) {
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
    const auto region =
        engine.buildGround(terrain.geometry(), {point(-8, -8, -2), point(8, 8, 4)}, ground);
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
    settings.tracking.motionPlan.smoothing.mode = SmoothingMode::linear;
    const auto agent = engine.createAgent(settings);
    require(agent.has_value(), "host-owned Ground agent");
    PhysicsWorld world;
    const Vec3 centerOffset{0, 0, scenario.agent.radius + scenario.agent.halfHeight};
    require(world.initialize(terrain, scenario, scenario.agent.start + centerOffset),
            "physical host initialized");
    require(world.allowSleeping(false) && world.state().active,
            "sleep permission does not immediately stop an active body");
    require(world.allowSleeping(true), "host explicitly permits solver-owned rest");
    const auto label = std::to_string(scale) + '-' + std::to_string(turn) + '-'
                       + std::to_string(reverse) + '-' + std::to_string(barrier);
    std::ofstream trace(output / (label + ".csv"));
    require(bool(trace), "explicit trace owner");
    trace << "leg,tick,px,py,pz,vx,vy,vz,ax,ay,az,dx,dy,dz,state,active,terrainContacts\n";
    PhysicalJourney journey{scenario, settings, engine, *agent, world, centerOffset, trace};
    journey.travel(scenario.agent.goal, 0);
    journey.travel(scenario.agent.start, 1);
    trace.flush();
    require(bool(trace), "physical trace write completed");
}

} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2 || (argc == 3 && std::string(argv[2]) == "--barrier"),
                "explicit output directory required; optional --barrier reproduces the open corner "
                "failure");
        PhysicsWorld uninitialized;
        require(!uninitialized.allowSleeping(true) && !uninitialized.allowSleeping(false),
                "sleep permission refuses an absent body");
        std::filesystem::create_directories(argv[1]);
        std::size_t count{};
        for (float scale : {.5F, 1.F, 2.F})
            for (bool turn : {false, true})
                for (bool reverse : {false, true}) {
                    walk(scale, turn, reverse, argc == 3, argv[1]);
                    count += 2;
                }
        std::cout << "sleep_permission_refusals=2 ground_physics_walks=" << count << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
