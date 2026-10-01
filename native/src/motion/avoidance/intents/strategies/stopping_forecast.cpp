#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_collision.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_strategy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/stopping_arrival.h>
#include <beyond_the_stars/motion/avoidance/intents/stopping_detour.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <span>
#include <utility>
#include <vector>
namespace beyond_the_stars::avoidance_detail {
namespace {
bool stoppingBaseline(IntentForecast& actor,
                      const MovementController* source,
                      MotionIntentCache& cache,
                      const AvoidanceIntentSettings& settings,
                      AvoidanceIntentResult& result) {
    auto preferred = actor.observation.preferred;
    if (source) {
        if (!actor.snapshot && !captureIntentController(actor, cache, *source))
            return false;
        actor.snapshot->braking(true);
        const auto command = actor.snapshot->update(actor.observation.state, cache.timeStep);
        if (!command.valid)
            return false;
        preferred = command.desiredVelocity;
    }
    return forecastIntentActor(actor, source, cache, settings, result, true, preferred);
}
std::pmr::vector<std::size_t> improvementOrder(MotionIntentCache& cache) {
    std::pmr::vector<std::size_t> order(&cache.resource);
    order.reserve(cache.actors.size());
    for (std::size_t i = 0; i < cache.actors.size(); ++i)
        order.push_back(i);
    const auto speed = [&](std::size_t i) {
        const auto& value = cache.actors[i].observation;
        return value.preferred == Vec3{} ? std::numeric_limits<float>::infinity()
                                         : value.state.velocity.lengthSquared();
    };
    // Give stopped contenders the first opportunity to advance; fixed input order
    // otherwise starves the last actors when the improvement budget is consumed.
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const auto first = speed(a), second = speed(b);
        return first == second ? a < b : first < second;
    });
    return order;
}
bool fitsGroup(const IntentForecast& candidate,
               std::size_t replaced,
               MotionIntentCache& cache,
               const AvoidanceIntentSettings& settings,
               AvoidanceIntentResult& result) {
    for (std::size_t j = 0; j < cache.actors.size(); ++j)
        if (j != replaced
            && !certifyIntentPair(candidate, cache.actors[j], cache.timeStep, settings, result))
            return false;
    return true;
}
void resetTrajectory(IntentForecast& candidate) {
    candidate.points.clear();
    candidate.states.clear();
    candidate.snapshot.reset();
    candidate.bounds.reset();
}
bool improveWithDetour(IntentForecast& candidate,
                       const IntentForecast& actor,
                       const MovementController& source,
                       std::size_t replaced,
                       MotionIntentCache& cache,
                       const AvoidanceIntentSettings& settings,
                       AvoidanceIntentResult& result) {
    for (std::size_t alternative = 0; alternative < stoppingDetourProposalCount; ++alternative) {
        if (intent_admission_detail::interruption(settings, result))
            return false;
        resetTrajectory(candidate);
        const auto command =
            stoppingDetourCommand(candidate, actor, source, cache, alternative, settings, result);
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            return false;
        if (!command)
            continue;
        const bool forecast =
            forecastIntentActor(candidate, &source, cache, settings, result, true, command);
        if (forecast && fitsGroup(candidate, replaced, cache, settings, result))
            return true;
        if (result.status == AvoidanceIntentStatus::budgetExhausted
            || result.status == AvoidanceIntentStatus::interrupted)
            return false;
        // A rejected optional chord never discards a complete safe baseline.
        if (!forecast && result.forecastStatus == PathStatus::success)
            result.forecastStatus = PathStatus::noPath;
    }
    return false;
}
void prepareCandidate(IntentForecast& candidate, const IntentForecast& actor) {
    resetTrajectory(candidate);
    candidate.id = actor.id;
    candidate.revision = actor.revision;
    candidate.braking = actor.braking;
    candidate.observation = actor.observation;
    candidate.plan = actor.plan;
}
bool improveBlocked(MotionIntentCache& cache,
                    std::span<const AvoidanceMotionIntent> sources,
                    std::span<const std::size_t> blocked,
                    IntentForecast& candidate,
                    const AvoidanceIntentSettings& settings,
                    AvoidanceIntentResult& result) {
    for (const auto i : blocked) {
        if (intent_admission_detail::interruption(settings, result))
            return false;
        auto& actor = cache.actors[i];
        prepareCandidate(candidate, actor);
        result.status = AvoidanceIntentStatus::conflict;
        const bool accepted =
            improveWithDetour(candidate, actor, *sources[i].controller, i, cache, settings, result);
        if (accepted)
            std::swap(candidate, actor);
        else if (result.status == AvoidanceIntentStatus::budgetExhausted)
            break;
        else if (result.status != AvoidanceIntentStatus::conflict
                 && result.forecastStatus != PathStatus::noPath)
            return false;
    }
    return true;
}
bool improveStops(MotionIntentCache& cache,
                  std::span<const AvoidanceMotionIntent> sources,
                  const AvoidanceIntentSettings& settings,
                  AvoidanceIntentResult& result) {
    IntentForecast candidate(&cache.resource);
    std::pmr::vector<std::size_t> blocked(&cache.resource);
    blocked.reserve(cache.actors.size());
    for (const auto i : improvementOrder(cache)) {
        if (intent_admission_detail::interruption(settings, result))
            return false;
        auto& actor = cache.actors[i];
        const auto* source = sources[i].controller;
        if (!source)
            continue;
        prepareCandidate(candidate, actor);
        result.status = AvoidanceIntentStatus::forecastRejected;
        const auto arrival =
            stoppingArrivalCommand(actor, *source, cache, sources, settings, result);
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            break;
        if (result.status == AvoidanceIntentStatus::interrupted)
            return false;
        bool accepted =
            forecastIntentActor(candidate, source, cache, settings, result, true, arrival);
        // An optional inward proposal may meet a terrain boundary even though
        // the baseline stop is supported. Preserve that certified baseline.
        if (arrival && !accepted && result.status == AvoidanceIntentStatus::forecastRejected
            && result.forecastStatus == PathStatus::success)
            result.forecastStatus = PathStatus::noPath;
        if (!accepted && result.status == AvoidanceIntentStatus::budgetExhausted)
            break;
        if (!accepted && result.forecastStatus != PathStatus::noPath)
            return false;
        if (accepted)
            accepted = fitsGroup(candidate, i, cache, settings, result);
        if (!accepted && result.status == AvoidanceIntentStatus::conflict && !actor.braking)
            blocked.push_back(i);
        if (accepted)
            std::swap(candidate, actor);
        else if (result.status == AvoidanceIntentStatus::budgetExhausted)
            break;
        else if (result.status != AvoidanceIntentStatus::conflict
                 && result.forecastStatus != PathStatus::noPath)
            return false;
    }
    // Give every actor its ordinary improvement opportunity before optional detours.
    // Additional alternatives share only the budget left by that complete pass.
    return result.status == AvoidanceIntentStatus::budgetExhausted
           || improveBlocked(cache, sources, blocked, candidate, settings, result);
}
} // namespace
AvoidanceIntentResult forecastStoppingIntents(MotionIntentCache& cache,
                                              std::span<const AvoidanceMotionIntent> sources,
                                              const AvoidanceIntentSettings& settings) {
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::forecastRejected;
    for (std::size_t i = 0; i < cache.actors.size(); ++i) {
        if (intent_admission_detail::interruption(settings, result))
            return result;
        if (!stoppingBaseline(cache.actors[i], sources[i].controller, cache, settings, result))
            return result;
        for (std::size_t j = 0; j < i; ++j)
            if (!certifyIntentPair(
                    cache.actors[i], cache.actors[j], cache.timeStep, settings, result))
                return result;
    }
    // The baseline is complete and safe. Optional proposals share its remaining
    // work budget; a refused proposal never changes the last certified group.
    if (!improveStops(cache, sources, settings, result))
        return result;
    return completeIntentForecast(cache, settings, result);
}
} // namespace beyond_the_stars::avoidance_detail
