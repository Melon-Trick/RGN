#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct JourneyOptions {
    bool barrier;
    SmoothingMode smoothing;
};
JourneyOptions journeyOptions(int argc, char** argv) {
    require(argc == 2 || ((argc == 3 || argc == 4) && std::string(argv[2]) == "--barrier"),
            "explicit output directory required; optional --barrier [smoothing-id]");
    SmoothingMode mode = SmoothingMode::linear;
    if (argc == 4) {
        std::size_t consumed{};
        const auto value = std::stoul(argv[3], &consumed);
        require(
            consumed == std::string(argv[3]).size()
                && value <= static_cast<unsigned long>(SmoothingMode::gradientDescentNaturalSpline),
            "unknown smoothing identity");
        mode = static_cast<SmoothingMode>(value);
    }
    return {argc >= 3, mode};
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
              << actual.terrainContacts << ',' << frame.movement.target.x << ','
              << frame.movement.target.y << ',' << frame.movement.target.z << ','
              << frame.movement.desiredAcceleration.x << ',' << frame.movement.desiredAcceleration.y
              << ',' << frame.movement.desiredAcceleration.z << ','
              << frame.movement.remainingDistance << ',' << frame.movement.pathPointIndex << ','
              << frame.movement.reachedPathEnd << '\n';
    }

    void recordRoute(std::size_t leg) const {
        const auto plan = engine.motionPlan(agent);
        require(plan.has_value(), "admitted route remains inspectable");
        const auto fitting = plan->fittingStatus();
        std::cout << "ground_plan leg=" << leg << " status=" << static_cast<int>(plan->status())
                  << " fitting=" << (fitting ? static_cast<int>(*fitting) : -1)
                  << " points=" << plan->path().points.size() << '\n';
        for (const auto& point : plan->path().points)
            std::cout << "ground_point=" << point.position.x << ',' << point.position.y << ','
                      << point.position.z << " speed=" << point.recommendedSpeed << '\n';
        if (plan->status() == MotionPlanStatus::fittingFailed && plan->constraint())
            for (std::size_t i = 1; i < plan->path().points.size(); ++i) {
                const auto from = plan->path().points[i - 1].position;
                const auto to = plan->path().points[i].position;
                if (!plan->constraint()->permitsSegment(from, to, plan->clearanceRadius()))
                    std::cout << "source_chord_refused=" << i - 1 << " -> " << i << '\n';
            }
    }

    void advance(Vec3 desiredVelocity) {
        previousVelocity = world.state().velocity;
        require(world.step(desiredVelocity,
                           static_cast<float>(elapsed) * scenario.timeStep,
                           scenario.timeStep),
                "only the physical host advances the body");
        ++elapsed;
    }

    void recordConstraintWitness(const MovementState& state, std::size_t index) const {
        const PhysicsTerrainContactQuery query{{0, 0, 1}, .0001F * scenario.terrain.cellSize, .0001F};
        const auto contact = world.terrainContact(query);
        std::cout << "physical_terrain_witness status=" << static_cast<int>(contact.status)
                  << " normal=" << contact.normal.x << ',' << contact.normal.y << ',' << contact.normal.z
                  << " point=" << contact.position.x << ',' << contact.position.y << ',' << contact.position.z
                  << " penetration=" << contact.penetration << '\n';
        const auto plan = engine.motionPlan(agent);
        if (!plan)
            return;
        const auto leaf = plan->segment(engine.status(agent).segmentIndex);
        if (!leaf || !leaf->constraint() || index + 1 >= leaf->path().points.size())
            return;
        const auto& points = leaf->path().points;
        const auto native = points[index].position;
        const auto next = points[index + 1].position;
        const Vec3 starts[]{
            state.position,
            native,
            {native.x, native.y, state.position.z},
            {state.position.x, state.position.y, native.z},
            {std::nextafter(state.position.x, next.x), state.position.y, state.position.z},
            {state.position.x, std::nextafter(state.position.y, next.y), state.position.z}};
        for (const auto start : starts)
            std::cout << "support_chord=" << start.x << ',' << start.y << ',' << start.z << " -> "
                      << next.x << ',' << next.y << ',' << next.z
                      << " contains=" << leaf->constraint()->contains(start) << " stationary="
                      << leaf->constraint()->permitsSegment(start, start, leaf->clearanceRadius())
                      << " permitted="
                      << leaf->constraint()->permitsSegment(start, next, leaf->clearanceRadius())
                      << '\n';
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
        recordRoute(leg);
        bool woke{};
        std::size_t lastPoint{};
        for (std::size_t tick = 0; tick < scenario.maximumSteps; ++tick) {
            const auto state = observation();
            const auto frame = engine.update(agent, state, scenario.timeStep);
            if (frame.movement.valid)
                lastPoint = frame.movement.pathPointIndex;
            record(leg, state, frame);
            if (frame.state == NavigationEngineAgentState::failed) {
                recordConstraintWitness(state, lastPoint);
                throw std::runtime_error("physical Ground journey refused: " + frame.message);
            }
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
        recordConstraintWitness(observation(), lastPoint);
        throw std::runtime_error(
            "physical Ground journey did not reach its goal before the fixture limit");
    }
};

void velocityDelivery() {
    std::size_t variants{};
    for (float scale : {.5F, 1.F, 2.F})
        for (float step : {1.F / 128, 1.F / 64, 1.F / 32})
            for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
                for (float sign : {-1.F, 1.F}) {
                    Scenario scenario;
                    scenario.name = "free-body-velocity-delivery";
                    scenario.timeStep = step;
                    scenario.terrain.resolution = 17;
                    scenario.terrain.cellSize = scale;
                    scenario.terrain.amplitude = 0;
                    scenario.agent.radius = .25F * scale;
                    scenario.agent.halfHeight = .5F * scale;
                    scenario.agent.maximumAcceleration = 32 * scale;
                    scenario.agent.gravityFactor = 0;
                    scenario.obstacle.center = Vec3{6, 6, 0} * scale;
                    scenario.obstacle.halfExtents = Vec3{.25F, .25F, .5F} * scale;
                    scenario.obstacle.travelDistance = 0;
                    const Terrain terrain{scenario};
                    PhysicsWorld world;
                    const Vec3 center = Vec3{4, 4, 4} * scale;
                    require(world.initialize(terrain, scenario, center), "free body initialized");
                    const auto before = world.state();
                    for (float refusedStep : {std::numeric_limits<float>::max(),
                                              std::numeric_limits<float>::denorm_min()}) {
                        require(!world.step({}, 0, refusedStep),
                                "non-invertible or unrepresentable actuation refuses");
                        const auto unchanged = world.state();
                        require(unchanged.position == before.position
                                    && unchanged.velocity == before.velocity
                                    && unchanged.obstaclePosition == before.obstaclePosition
                                    && unchanged.terrainContacts == before.terrainContacts
                                    && unchanged.obstacleContacts == before.obstacleContacts
                                    && unchanged.active == before.active,
                                "servo preflight refusal does not publish a new physical state");
                    }
                    const auto toward = sign * std::numeric_limits<float>::infinity();
                    const float origin = dot(center, axis);
                    const float gap = std::nextafter(origin, toward) - origin;
                    const auto requested = axis * std::nextafter(gap / (2 * step), toward);
                    require(world.step(requested, 0, step), "bounded velocity request applied");
                    const auto actual = world.state();
                    require(actual.finite() && actual.terrainContacts == 0
                                && actual.obstacleContacts == 0,
                            "free-space velocity delivery has no contact intervention");
                    require(dot(actual.position - center, axis) * sign > 0,
                            "passive drag must not erase an otherwise representable request");
                    ++variants;
                }
    std::cout << "free_body_velocity_variants=" << variants
              << " servo_preflight_refusals=" << variants * 2 << '\n';
}

void walk(float scale,
          bool turn,
          bool reverse,
          bool barrier,
          SmoothingMode smoothing,
          const std::filesystem::path& output) {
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
    const auto label = std::to_string(scale) + '-' + std::to_string(turn) + '-'
                       + std::to_string(reverse) + '-' + std::to_string(barrier);
    std::ofstream trace(output / (label + ".csv"));
    require(bool(trace), "explicit trace owner");
    trace << std::setprecision(std::numeric_limits<float>::max_digits10);
    trace << "leg,tick,px,py,pz,vx,vy,vz,ax,ay,az,dx,dy,dz,state,active,terrainContacts,"
             "tx,ty,tz,dax,day,daz,remaining,pathPoint,reached\n";
    PhysicalJourney journey{scenario, settings, engine, *agent, world, centerOffset, trace};
    journey.travel(scenario.agent.goal, 0);
    journey.travel(scenario.agent.start, 1);
    trace.flush();
    require(bool(trace), "physical trace write completed");
}

} // namespace
int main(int argc, char** argv) {
    try {
        const auto options = journeyOptions(argc, argv);
        PhysicsWorld uninitialized;
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10);
        require(!uninitialized.allowSleeping(true) && !uninitialized.allowSleeping(false),
                "sleep permission refuses an absent body");
        std::filesystem::create_directories(argv[1]);
        velocityDelivery();
        std::size_t count{};
        std::size_t failures{};
        for (float scale : {.5F, 1.F, 2.F})
            for (bool turn : {false, true})
                for (bool reverse : {false, true}) {
                    try {
                        walk(scale, turn, reverse, options.barrier, options.smoothing, argv[1]);
                        count += 2;
                    } catch (const std::exception& error) {
                        if (!options.barrier)
                            throw;
                        ++failures;
                        std::cerr << "barrier_case=" << scale << ',' << turn << ',' << reverse
                                  << " error=" << error.what() << '\n';
                    }
                }
        std::cout << "sleep_permission_refusals=2 ground_physics_walks=" << count
                  << " barrier_failures=" << failures << '\n';
        if (failures != 0)
            return 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
