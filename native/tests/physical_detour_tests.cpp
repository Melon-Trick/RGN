#include "physical_detour_tests.h"

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/avoidance_motion_algorithm.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/intent_preparation.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_detour.h>
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>

#include "physical_intent_fixture.h"

using namespace physical_intent_test;
namespace {
std::optional<float> unrelatedAdvance(std::size_t quota, bool detours) {
    Fixture blocked, free;
    auto profile = blocked.profile;
    profile.moveOnlyInFacingDirection = !detours;
    MovementController contender(profile);
    require(contender.setMotionPlan(requiredMotionPlan(blocked.controller)),
            "blocked proposal plan");
    Path path;
    path.points = {{{10, 0, 0}}, {{13, 0, 0}}};
    require(free.controller.setMotionPlan(
                MotionPlan::buildConstrained(path, free.support, profile.radius)),
            "unrelated proposal plan");
    free.runtime.agents[0].state.position = {10, 0, 0};
    free.prefer();
    AvoidanceIntentSettings settings;
    settings.maximumForecastSteps = quota;
    MotionIntentCache cache(settings, blocked.runtime.timeStep());
    cache.actors.reserve(3);
    cache.commands.resize(3);
    const std::array<AvoidanceMotionIntent, 3> sources{
        {{1, &contender, 1}, {2, &free.controller, 1}, {3, nullptr, 1}}};
    for (std::size_t i = 0; i < sources.size(); ++i) {
        auto& actor = cache.actors.emplace_back(&cache.resource);
        actor.id = i + 1;
        actor.observation = i == 1 ? free.runtime.agents[0] : blocked.runtime.agents[0];
        actor.observation.index = i;
        if (sources[i].controller)
            actor.plan = requiredMotionPlan(*sources[i].controller).sharedPath();
        else {
            actor.observation.state.position = {.40005F, 0, 0};
            actor.observation.preferred = {};
        }
    }
    const auto result = forecastStoppingIntents(cache, sources, settings);
    require(result.forecastSteps <= quota, "both proposal stages share the forecast quota");
    return result.status == AvoidanceIntentStatus::success ? std::optional(cache.commands[1].x)
                                                           : std::nullopt;
}
void ordinaryPassPrecedesDetours() {
    std::size_t eligible{};
    for (std::size_t quota = 4; quota <= 40; ++quota) {
        const auto ordinary = unrelatedAdvance(quota, false);
        if (!ordinary || *ordinary <= 0)
            continue;
        ++eligible;
        const auto optional = unrelatedAdvance(quota, true);
        require(optional && *optional >= *ordinary,
                "one blocked actor's detours cannot starve an unrelated ordinary proposal");
    }
    require(eligible > 0, "fairness control includes executable ordinary proposals");
}
void proposalGuards() {
    Fixture f;
    AvoidanceIntentSettings settings;
    MotionIntentCache cache(settings, f.runtime.timeStep());
    IntentForecast actor(&cache.resource), candidate(&cache.resource);
    actor.observation = f.runtime.agents[0];
    AvoidanceIntentResult result;
    actor.braking = true;
    require(
        !stoppingDetourCommand(candidate, actor, f.controller, cache, 0, settings, result).velocity
            && result.forecastSteps == 0,
        "host braking cannot turn into a detour");
    actor.braking = false;
    require(
        !stoppingDetourCommand(
             candidate, actor, f.controller, cache, stoppingDetourProposalCount, settings, result)
             .velocity,
        "proposal catalog has an explicit finite bound");
    result.forecastSteps = settings.maximumForecastSteps;
    require(
        !stoppingDetourCommand(candidate, actor, f.controller, cache, 0, settings, result).velocity
            && result.status == AvoidanceIntentStatus::budgetExhausted
            && result.forecastSteps == settings.maximumForecastSteps,
        "reentry validation shares the exact forecast budget");
    auto constrained = f.profile;
    constrained.moveOnlyInFacingDirection = true;
    MovementController directional(constrained);
    require(directional.setMotionPlan(requiredMotionPlan(f.controller)),
            "directional detour guard");
    result = {};
    require(
        !stoppingDetourCommand(candidate, actor, directional, cache, 0, settings, result).velocity
            && result.forecastSteps == 0,
        "holonomic detours cannot bypass a facing-constrained movement model");
    for (const float invalid : {0.F,
                                -.5F,
                                1.5F,
                                std::numeric_limits<float>::infinity(),
                                std::numeric_limits<float>::quiet_NaN()}) {
        result = {};
        require(!stoppingDetourCommand(
                     candidate, actor, f.controller, cache, 0, settings, result, invalid)
                        .velocity
                    && result.forecastSteps == 0,
                "invalid numerical search coordinates refuse before forecast work");
    }
    actor.observation.state.velocity = {.1F, 0, 0};
    result = {};
    require(!stoppingDetourCommand(candidate, actor, f.controller, cache, 0, settings, result, .5F)
                    .velocity
                && result.forecastSteps == 0,
            "a moving body cannot use zero as a refinement anchor");
    actor.observation.state.velocity = {};
    actor.observation.state.acceleration = {.1F, 0, 0};
    require(!stoppingDetourCommand(candidate, actor, f.controller, cache, 0, settings, result, .5F)
                    .velocity
                && result.forecastSteps == 0,
            "a body carrying acceleration cannot use zero as a refinement anchor");
}
void passStationaryBody(Vec3 forward, Vec3 up, float scale, bool reverse) {
    Fixture f;
    f.profile.radius *= scale;
    f.profile.height *= scale;
    f.profile.maximumSpeed *= scale;
    f.profile.maximumAcceleration *= scale;
    f.profile.maximumDeceleration *= scale;
    f.profile.maximumJerk *= scale;
    MovementControllerSettings controllerSettings;
    controllerSettings.lookAheadDistance *= scale;
    controllerSettings.slowdownDistance *= scale;
    controllerSettings.waypointTolerance *= scale;
    controllerSettings.progress.minimumProgressDistance *= scale;
    f.controller = MovementController(f.profile, controllerSettings);
    const Vec3 origin{7 * scale, -11 * scale, 5 * scale};
    const auto goal = origin + forward * (3 * scale);
    Path path;
    path.points = {{origin}, {goal}};
    require(
        f.controller.setMotionPlan(MotionPlan::buildConstrained(path, f.support, f.profile.radius)),
        "transformed detour plan");
    MovementState state;
    state.position = origin;
    state.forward = forward;
    state.up = up;
    AvoidanceSettings solverSettings;
    solverSettings.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem solver(solverSettings);
    AvoidanceAgentSettings agentSettings;
    agentSettings.radius = f.profile.radius;
    agentSettings.maximumSpeed = f.profile.maximumSpeed;
    agentSettings.velocityPlaneNormal = up;
    const auto moving = solver.addAgent(origin, agentSettings);
    const auto obstacle = origin + forward * (1.2F * scale);
    agentSettings.maximumSpeed = 0;
    const auto stationary = solver.addAgent(obstacle, agentSettings);
    require(moving && stationary, "real avoidance participants");
    AvoidanceMotionSettings motion;
    motion.algorithm = AvoidanceMotionAlgorithm::reciprocalBraking;
    motion.support(f.support, f.profile.radius);
    std::array<AvoidanceMotionIntent, 2> sources{
        {{*moving, &f.controller, 1}, {*stationary, nullptr, 1}}};
    if (reverse)
        std::swap(sources[0], sources[1]);
    AvoidanceIntentSettings settings;
    settings.forecastAlgorithm = AvoidanceForecastAlgorithm::stopping;
    bool arrived{};
    for (std::size_t step = 0; step < 600; ++step) {
        const auto previous = state.position;
        const auto command = f.controller.update(state, solverSettings.timeStep);
        require(command.valid && solver.observeMotion(*moving, f.profile, state, motion)
                    && solver.setPreferredVelocity(*moving, command.desiredVelocity),
                "live controller observed by physical solver");
        const auto result = solver.stepWithIntents(sources, settings);
        require(result.applied(), "detour keeps a certified physical continuation");
        state = *solver.motionState(*moving);
        const auto position = state.position;
        const auto delta = position - previous;
        const float square = delta.lengthSquared();
        const float phase =
            square > 0 ? std::clamp(dot(obstacle - previous, delta) / square, 0.F, 1.F) : 0.F;
        require(distance(previous + delta * phase, obstacle) >= 2 * f.profile.radius,
                "independent swept body separation during detour");
        if (distance(position, goal) <= controllerSettings.effectiveArrivalTolerance()
            && state.velocity == Vec3{} && state.acceleration == Vec3{}) {
            arrived = true;
            break;
        }
    }
    require(arrived, "stationary body on the direct route must not trap the moving participant");
}
void verifyStoppedDynamics(const MotionIntentCache& cache,
                           const NavigationAgentProfile& profile,
                           float step) {
    for (const auto& actor : cache.actors) {
        require(actor.states.back().velocity == Vec3{}
                    && actor.states.back().acceleration == Vec3{},
                "complete continuation reaches exact rest");
        for (std::size_t i = 1; i < actor.states.size(); ++i) {
            const auto& before = actor.states[i - 1];
            const auto& after = actor.states[i];
            require(motion_detail::permitsKinematicVelocity(after.velocity,
                                                            before.velocity,
                                                            before.acceleration,
                                                            profile.maximumSpeed,
                                                            profile.maximumAcceleration,
                                                            profile.maximumDeceleration,
                                                            profile.maximumJerk,
                                                            step),
                    "every refined step respects body dynamics");
            require(permitsKinematicPosition(before.position, after.velocity, step, after.position),
                    "every refined step uses the common integrator");
        }
    }
}
void verifyFrozenSpheres(const IntentForecast& moving,
                         std::span<const Vec3> positions,
                         float radius) {
    // Independent relative segment distance over each retained chord against frozen
    // spheres. O(P*N) time, O(1) scratch for P retained points and N participants;
    // serialization, native pair oracles and forecast storage are separate costs.
    for (std::size_t k = 1; k < moving.points.size(); ++k) {
        const auto a = moving.points[k - 1].position;
        const auto b = moving.points[k].position;
        for (std::size_t j = 1; j < positions.size(); ++j) {
            const double dx = double(b.x) - double(a.x);
            const double dy = double(b.y) - double(a.y);
            const double dz = double(b.z) - double(a.z);
            const double square = dx * dx + dy * dy + dz * dz;
            const double vx = double(positions[j].x) - double(a.x);
            const double vy = double(positions[j].y) - double(a.y);
            const double vz = double(positions[j].z) - double(a.z);
            const double phase =
                square > 0 ? std::clamp((vx * dx + vy * dy + vz * dz) / square, 0., 1.) : 0.;
            const double x = double(a.x) + phase * dx - double(positions[j].x);
            const double y = double(a.y) + phase * dy - double(positions[j].y);
            const double z = double(a.z) + phase * dz - double(positions[j].z);
            require(std::sqrt(x * x + y * y + z * z) >= 2 * double(radius),
                    "independent swept-sphere separation");
        }
    }
}
void exactRestRefinement(Vec3 forward, Vec3 up, float scale, bool reverse, bool narrow) {
    Fixture f;
    f.profile.radius *= scale;
    f.profile.height *= scale;
    f.profile.maximumSpeed *= scale;
    f.profile.maximumAcceleration *= scale;
    f.profile.maximumDeceleration *= scale;
    f.profile.maximumJerk *= scale;
    MovementControllerSettings owner;
    owner.lookAheadDistance *= scale;
    owner.slowdownDistance *= scale;
    owner.waypointTolerance *= scale;
    f.controller = MovementController(f.profile, owner);
    const Vec3 origin =
        narrow ? forward * (.25F * scale) : Vec3{.25F * scale, -.5F * scale, .125F * scale};
    const auto side = cross(forward, up);
    if (narrow) {
        f.support->slabNormal = side;
        f.support->slabHalfWidth = .0001F * scale;
    }
    Path path;
    path.points = {{origin}, {origin + forward * (3 * scale)}};
    require(
        f.controller.setMotionPlan(MotionPlan::buildConstrained(path, f.support, f.profile.radius)),
        "private exact-rest refinement plan");
    f.runtime.agents[0].state.position = origin;
    f.runtime.agents[0].state.forward = forward;
    f.runtime.agents[0].state.up = up;
    f.prefer();
    AvoidanceIntentSettings settings;
    settings.forecastAlgorithm = AvoidanceForecastAlgorithm::stopping;
    MotionIntentCache cache(settings, f.runtime.timeStep());
    const std::size_t count = narrow ? 2 : 4;
    cache.actors.reserve(count);
    cache.commands.resize(count);
    std::array<AvoidanceMotionIntent, 4> sources;
    const std::array positions{origin,
                               origin + forward * (.40005F * scale),
                               origin + side * (.40005F * scale),
                               origin - side * (.40005F * scale)};
    for (std::size_t order = 0; order < count; ++order) {
        const auto index = reverse ? count - order - 1 : order;
        sources[order] = {index + 1, index ? nullptr : &f.controller, 1};
        auto& actor = cache.actors.emplace_back(&cache.resource);
        actor.id = index + 1;
        actor.revision = 1;
        actor.observation = f.runtime.agents[0];
        actor.observation.radius = f.profile.radius;
        actor.observation.clearanceRadius = f.profile.radius;
        actor.observation.profile = intentKinematicProfile(f.profile);
        actor.observation.effectiveMaximumSpeed = f.profile.maximumSpeed;
        actor.observation.index = index;
        actor.observation.state.position = positions[index];
        if (index)
            actor.observation.preferred = {};
        else
            actor.plan = requiredMotionPlan(f.controller).sharedPath();
    }
    if (narrow) {
        IntentForecast probe(&cache.resource);
        AvoidanceIntentResult work;
        const auto& actor = cache.actors[reverse ? count - 1 : 0];
        const auto full =
            stoppingDetourCommand(probe, actor, f.controller, cache, 0, settings, work);
        require(!full.velocity && full.refinable,
                "full-size reentry refusal retains a direction for smaller proposals");
    }
    const auto result = forecastStoppingIntents(
        cache, std::span<const AvoidanceMotionIntent>(sources).first(count), settings);
    require(result.status == AvoidanceIntentStatus::success,
            "refinement retains a complete safe group");
    require(cache.commands[0] != Vec3{}, "exact-rest pocket admits a bounded finer displacement");
    require(result.forecastSteps <= settings.maximumForecastSteps
                && result.pairChecks <= settings.maximumPairChecks,
            "refinement stays inside original shared work limits");
    for (std::size_t index = 1; index < count; ++index)
        require(cache.commands[index] == Vec3{}, "frozen occupants remain frozen");
    verifyStoppedDynamics(cache, f.profile, f.runtime.timeStep());
    verifyFrozenSpheres(cache.actors[reverse ? count - 1 : 0],
                        std::span<const Vec3>(positions).first(count),
                        f.profile.radius);
}
} // namespace
void physicalDetourContracts() {
    physicalTerrainDetourContracts();
    ordinaryPassPrecedesDetours();
    proposalGuards();
    constexpr std::array forwards{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    constexpr std::array ups{Vec3{0, 0, 1}, Vec3{0, 0, 1}, Vec3{0, 1, 0}};
    for (std::size_t axis = 0; axis < forwards.size(); ++axis)
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.25F, 1.F, 4.F})
                for (const bool reverse : {false, true}) {
                    passStationaryBody(forwards[axis] * sign, ups[axis], scale, reverse);
                    exactRestRefinement(forwards[axis] * sign, ups[axis], scale, reverse, false);
                    exactRestRefinement(forwards[axis] * sign, ups[axis], scale, reverse, true);
                }
}
