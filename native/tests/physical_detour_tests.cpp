#include "physical_detour_tests.h"

#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_strategy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/intents/stopping_detour.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>

#include "physical_intent_fixture.h"

using namespace physical_intent_test;
namespace {
std::optional<float> unrelatedAdvance(std::size_t quota, bool detours) {
    Fixture blocked, free;
    auto profile = blocked.profile;
    profile.moveOnlyInFacingDirection = !detours;
    MovementController contender(profile);
    require(contender.setMotionPlan(*blocked.controller.motionPlan()), "blocked proposal plan");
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
            actor.plan = sources[i].controller->motionPlan()->sharedPath();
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
    require(!stoppingDetourCommand(candidate, actor, f.controller, cache, 0, settings, result)
                && result.forecastSteps == 0,
            "host braking cannot turn into a detour");
    actor.braking = false;
    require(
        !stoppingDetourCommand(
            candidate, actor, f.controller, cache, stoppingDetourProposalCount, settings, result),
        "proposal catalog has an explicit finite bound");
    result.forecastSteps = settings.maximumForecastSteps;
    require(!stoppingDetourCommand(candidate, actor, f.controller, cache, 0, settings, result)
                && result.status == AvoidanceIntentStatus::budgetExhausted
                && result.forecastSteps == settings.maximumForecastSteps,
            "reentry validation shares the exact forecast budget");
    auto constrained = f.profile;
    constrained.moveOnlyInFacingDirection = true;
    MovementController directional(constrained);
    require(directional.setMotionPlan(*f.controller.motionPlan()), "directional detour guard");
    result = {};
    require(!stoppingDetourCommand(candidate, actor, directional, cache, 0, settings, result)
                && result.forecastSteps == 0,
            "holonomic detours cannot bypass a facing-constrained movement model");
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
} // namespace
void physicalDetourContracts() {
    ordinaryPassPrecedesDetours();
    proposalGuards();
    constexpr std::array forwards{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    constexpr std::array ups{Vec3{0, 0, 1}, Vec3{0, 0, 1}, Vec3{0, 1, 0}};
    for (std::size_t axis = 0; axis < forwards.size(); ++axis)
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.25F, 1.F, 4.F})
                for (const bool reverse : {false, true})
                    passStationaryBody(forwards[axis] * sign, ups[axis], scale, reverse);
}
