
#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_collision.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_strategy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/constraints/kinematic_velocity_bounds.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>
#include <beyond_the_stars/motion/control/motion_schedule_rollout.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <limits>
#include <memory_resource>
#include <optional>
#include <utility>

#include "beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h"

namespace beyond_the_stars::avoidance_detail {
namespace {
struct ForecastRefused : std::exception {};
void admitCapture(IntentForecast& actor,
                  MotionIntentCache& cache,
                  const MovementController& source) {
    const auto domains = source.agent().domains.values().size();
    const auto actions = source.agent().actions.values().size();
    if (domains > std::numeric_limits<std::size_t>::max() / sizeof(NavDomain)
        || actions > std::numeric_limits<std::size_t>::max() / sizeof(NavAction)
        || actions * sizeof(NavAction)
               > std::numeric_limits<std::size_t>::max() - domains * sizeof(NavDomain))
        throw foundation_detail::MemoryBudgetExceeded{};
    const auto bytes = domains * sizeof(NavDomain) + actions * sizeof(NavAction);
    auto local = cache.local.tryReserve(bytes);
    if (!local)
        throw foundation_detail::MemoryBudgetExceeded{};
    actor.localCapture = std::move(*local);
    if (cache.outer.budget()) {
        auto shared = cache.outer.budget()->tryReserve(bytes);
        if (!shared)
            throw foundation_detail::MemoryBudgetExceeded{};
        actor.sharedCapture = std::move(*shared);
    }
}
} // namespace

MotionIntentCache::MotionIntentCache(const AvoidanceIntentSettings& settings, float step)
    : outer(settings.execution.memoryBudget), local(settings.maximumBytes),
      resource(local,
               foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
               outer.get() ? static_cast<std::pmr::memory_resource*>(outer.get())
                           : std::pmr::get_default_resource()),
      actors(&resource), commands(&resource), maximumAgents(settings.maximumAgents),
      maximumSteps(settings.maximumForecastSteps), maximumChecks(settings.maximumPairChecks),
      retrySteps(settings.retrySteps), timeStep(step),
      forecastAlgorithm(settings.forecastAlgorithm) {
    auto reservation = local.tryReserve(sizeof(MotionIntentCache));
    if (!reservation)
        throw foundation_detail::MemoryBudgetExceeded{};
    fixed = std::move(*reservation);
}
bool captureIntentController(IntentForecast& actor,
                             MotionIntentCache& cache,
                             const MovementController& source) {
    admitCapture(actor, cache, source);
    actor.snapshot = snapshotMotionController(source);
    return actor.snapshot.has_value();
}
std::array<float, 7> intentKinematicProfile(const NavigationAgentProfile& p) {
    return {p.radius,
            p.height,
            p.maximumSpeed,
            p.maximumAcceleration,
            p.maximumDeceleration,
            p.maximumJerk,
            p.maximumTurnRateRadians};
}

bool forecastIntentActor(IntentForecast& actor,
                         const MovementController* source,
                         MotionIntentCache& cache,
                         const AvoidanceIntentSettings& settings,
                         AvoidanceIntentResult& result,
                         bool stopping,
                         std::optional<Vec3> firstCommand) {
    const auto& observation = actor.observation;
    const auto& old = observation.state;
    const auto preferred = firstCommand.value_or(observation.preferred);
    result.forecastStatus = PathStatus::success;
    result.agent = actor.id;
    actor.points.push_back({old.position + observation.centerOffset, 0.});
    actor.states.push_back(old);
    if (!source) {
        sealIntentBounds(actor);
        return true;
    }
    if (result.forecastSteps == settings.maximumForecastSteps) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
        return false;
    }
    const auto& p = observation.profile;
    if (!motion_detail::permitsKinematicVelocity(preferred,
                                                 old.velocity,
                                                 old.acceleration,
                                                 observation.effectiveMaximumSpeed,
                                                 p[3],
                                                 p[4],
                                                 p[5],
                                                 cache.timeStep))
        return false;
    auto next = old;
    next.position = integrateKinematicPosition(old.position, preferred, cache.timeStep);
    next.velocity = preferred;
    next.acceleration = (next.velocity - old.velocity) / cache.timeStep;
    if (observation.support
        && !observation.support->permitsSegment(
            old.position, next.position, observation.clearanceRadius))
        return false;
    // The first requested step also consumes the shared work allowance.
    ++result.forecastSteps;
    if (result.forecastSteps == settings.maximumForecastSteps) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
        return false;
    }
    if (!actor.snapshot && !captureIntentController(actor, cache, *source)) {
        result.status = AvoidanceIntentStatus::unsupportedCapability;
        return false;
    }
    const auto schedule = NavigationMotionScheduleSettings{}
                              .start(static_cast<double>(cache.timeStep))
                              .step(cache.timeStep)
                              .steps(settings.maximumForecastSteps - result.forecastSteps)
                              .hold(0)
                              .offset(observation.centerOffset)
                              .brake(stopping || source->isBraking());
    NavigationMotionSchedule forecast;
    try {
        forecast = motion_detail::rolloutMotion(
            *actor.snapshot,
            next,
            schedule,
            actor.points,
            settings.execution,
            [&](const MovementState& state, double) {
                const auto& previous = actor.states.back();
                if (!motion_detail::permitsKinematicVelocity(state.velocity,
                                                             previous.velocity,
                                                             previous.acceleration,
                                                             observation.effectiveMaximumSpeed,
                                                             p[3],
                                                             p[4],
                                                             p[5],
                                                             cache.timeStep)
                    || !permitsKinematicPosition(
                        previous.position, state.velocity, cache.timeStep, state.position)
                    || (observation.support
                        && !observation.support->permitsSegment(
                            previous.position, state.position, observation.clearanceRadius)))
                    throw ForecastRefused{};
                actor.states.push_back(state);
            });
    } catch (const ForecastRefused&) {
        result.forecastSteps += actor.states.size() - 1;
        result.forecastStatus = PathStatus::noPath;
        return false;
    }
    result.forecastSteps += forecast.steps;
    result.forecastStatus = forecast.status;
    if (forecast.status != PathStatus::success) {
        if (forecast.status == PathStatus::budgetExceeded)
            result.status = AvoidanceIntentStatus::budgetExhausted;
        else if (forecast.status == PathStatus::cancelled
                 || forecast.status == PathStatus::timedOut)
            result.status = AvoidanceIntentStatus::interrupted;
        return false;
    }
    if (forecast.terminal.velocity != Vec3{} || forecast.terminal.acceleration != Vec3{})
        return false;
    sealIntentBounds(actor);
    return true;
}

AvoidanceIntentResult completeIntentForecast(MotionIntentCache& cache,
                                             const AvoidanceIntentSettings& settings,
                                             AvoidanceIntentResult result) {
    double end = 2. * static_cast<double>(cache.timeStep);
    for (const auto& actor : cache.actors) {
        cache.commands[actor.observation.index] =
            actor.states.size() > 1 ? actor.states[1].velocity : Vec3{};
        end = std::max(end, actor.points.back().seconds + static_cast<double>(cache.timeStep));
    }
    for (auto& actor : cache.actors) {
        if (intent_admission_detail::interruption(settings, result))
            return result;
        actor.points.push_back({actor.points.back().position, end});
    }
    result.status = AvoidanceIntentStatus::success;
    result.forecastStatus = PathStatus::success;
    result.agent = result.otherAgent = 0;
    result.conflictSeconds = 0;
    return result;
}
} // namespace beyond_the_stars::avoidance_detail
