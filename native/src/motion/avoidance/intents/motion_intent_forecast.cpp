
#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/constraints/kinematic_velocity_bounds.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>
#include <beyond_the_stars/motion/control/motion_schedule_rollout.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <limits>
#include <memory_resource>
#include <span>
#include <utility>

#include "beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h"

namespace beyond_the_stars::avoidance_detail {
namespace {
struct ForecastRefused : std::exception {};
bool interrupted(const QueryControl& control, AvoidanceIntentResult& result) {
    result.forecastStatus = query_detail::interruptionStatus(control);
    if (result.forecastStatus == PathStatus::success)
        return false;
    result.status = AvoidanceIntentStatus::interrupted;
    return true;
}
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
      retrySteps(settings.retrySteps), timeStep(step) {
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

AvoidanceIntentResult forecastIntents(MotionIntentCache& cache,
                                      std::span<const AvoidanceMotionIntent> sources,
                                      const AvoidanceIntentSettings& settings) {
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::forecastRejected;
    double end = 2. * static_cast<double>(cache.timeStep);
    for (std::size_t i = 0; i < cache.actors.size(); ++i) {
        if (interrupted(settings.execution, result))
            return result;
        auto& actor = cache.actors[i];
        const auto& observation = actor.observation;
        const auto& old = observation.state;
        result.agent = actor.id;
        actor.points.push_back({old.position + observation.centerOffset, 0.});
        actor.states.push_back(old);
        const auto* source = sources[i].controller;
        if (!source)
            continue;
        if (result.forecastSteps == settings.maximumForecastSteps) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return result;
        }
        const auto& p = observation.profile;
        if (!motion_detail::permitsKinematicVelocity(observation.preferred,
                                                     old.velocity,
                                                     old.acceleration,
                                                     observation.effectiveMaximumSpeed,
                                                     p[3],
                                                     p[4],
                                                     p[5],
                                                     cache.timeStep))
            return result;
        auto next = old;
        next.position =
            integrateKinematicPosition(old.position, observation.preferred, cache.timeStep);
        next.velocity = observation.preferred;
        next.acceleration = (next.velocity - old.velocity) / cache.timeStep;
        if (observation.support
            && !observation.support->permitsSegment(
                old.position, next.position, observation.clearanceRadius))
            return result;
        // The first requested step also consumes the shared work allowance.
        ++result.forecastSteps;
        if (result.forecastSteps == settings.maximumForecastSteps) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return result;
        }
        if (!actor.snapshot && !captureIntentController(actor, cache, *source)) {
            result.status = AvoidanceIntentStatus::unsupportedCapability;
            return result;
        }
        const auto schedule = NavigationMotionScheduleSettings{}
                                  .start(static_cast<double>(cache.timeStep))
                                  .step(cache.timeStep)
                                  .steps(settings.maximumForecastSteps - result.forecastSteps)
                                  .hold(0)
                                  .offset(observation.centerOffset)
                                  .brake(source->isBraking());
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
            return result;
        }
        result.forecastSteps += forecast.steps;
        result.forecastStatus = forecast.status;
        if (forecast.status != PathStatus::success) {
            if (forecast.status == PathStatus::budgetExceeded)
                result.status = AvoidanceIntentStatus::budgetExhausted;
            else if (forecast.status == PathStatus::cancelled
                     || forecast.status == PathStatus::timedOut)
                result.status = AvoidanceIntentStatus::interrupted;
            return result;
        }
        if (forecast.terminal.velocity != Vec3{} || forecast.terminal.acceleration != Vec3{})
            return result;
        end = std::max(end, actor.points.back().seconds + static_cast<double>(cache.timeStep));
    }
    for (auto& actor : cache.actors) {
        if (interrupted(settings.execution, result))
            return result;
        actor.points.push_back({actor.points.back().position, end});
    }
    for (std::size_t i = 0; i < cache.actors.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            const auto& a = cache.actors[i];
            const auto& b = cache.actors[j];
            std::size_t x = 1, y = 1;
            while (x < a.points.size() && y < b.points.size()) {
                if (interrupted(settings.execution, result))
                    return result;
                if (result.pairChecks == settings.maximumPairChecks) {
                    result.status = AvoidanceIntentStatus::budgetExhausted;
                    result.forecastStatus = PathStatus::budgetExceeded;
                    return result;
                }
                ++result.pairChecks;
                const auto conflict = coordination_detail::firstConflict(
                    a.points[x - 1],
                    a.points[x],
                    b.points[y - 1],
                    b.points[y],
                    static_cast<double>(a.observation.radius)
                        + static_cast<double>(b.observation.radius));
                if (conflict) {
                    result.status = AvoidanceIntentStatus::conflict;
                    result.agent = a.id;
                    result.otherAgent = b.id;
                    result.conflictSeconds = *conflict;
                    return result;
                }
                const auto ta = a.points[x].seconds, tb = b.points[y].seconds;
                if (ta <= tb)
                    ++x;
                if (tb <= ta)
                    ++y;
            }
        }
    }
    result.status = AvoidanceIntentStatus::success;
    result.forecastStatus = PathStatus::success;
    result.agent = 0;
    return result;
}
} // namespace beyond_the_stars::avoidance_detail
