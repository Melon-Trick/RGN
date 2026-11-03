#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_detour.h>
#include <rgn/motion/avoidance/intents/stopping_pair_improvement.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/schedule/controller_capture.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <new>
#include <stdexcept>

namespace rgn::avoidance_detail {
bool preservesForecastAdvance(const IntentForecast& candidate,
                              const IntentForecast& baseline) noexcept {
    if (candidate.states.empty() || baseline.states.empty()
        || candidate.states.front().position != baseline.states.front().position
        || !baseline.observation.preferred.finite() || candidate.states.back().velocity != Vec3{}
        || candidate.states.back().acceleration != Vec3{}
        || baseline.states.back().velocity != Vec3{}
        || baseline.states.back().acceleration != Vec3{})
        return false;
    const auto preferred = baseline.observation.preferred;
    const auto count = std::max(candidate.states.size(), baseline.states.size());
    // P/Q already computed states share the cache's fixed step. Checking their
    // union of knots, with exact terminal holds, bounds the linear projected
    // displacement difference throughout that horizon. O(P+Q) arithmetic and
    // O(1) auxiliary/retained storage replace a first-command-only merit check;
    // this is a stronger quality check, not a speedup. No callbacks, captures,
    // allocation or reclamation occur here. Existing rollout/pair work limits
    // bound the supplied profiles; their separate costs and the final group
    // certificate remain unchanged. Double subtraction avoids rounding a world
    // translation into a float displacement before projecting it. A frozen local
    // preference does not establish arrival or progress after future replanning.
    for (std::size_t i = 0; i < count; ++i) {
        const auto next = candidate.states[std::min(i, candidate.states.size() - 1)].position;
        const auto old = baseline.states[std::min(i, baseline.states.size() - 1)].position;
        if (!next.finite() || !old.finite())
            return false;
        const double change = (double(next.x) - double(old.x)) * double(preferred.x)
                              + (double(next.y) - double(old.y)) * double(preferred.y)
                              + (double(next.z) - double(old.z)) * double(preferred.z);
        if (change < 0)
            return false;
    }
    return true;
}
namespace {
Vec3 firstVelocity(const IntentForecast& actor) {
    return actor.states.size() > 1 ? actor.states[1].velocity : Vec3{};
}
double preferredAdvance(Vec3 velocity, Vec3 preferred) {
    return double(velocity.x) * double(preferred.x) + double(velocity.y) * double(preferred.y)
           + double(velocity.z) * double(preferred.z);
}
bool failed(const AvoidanceIntentResult& result) {
    return result.status == AvoidanceIntentStatus::interrupted
           || result.status == AvoidanceIntentStatus::invalidInput;
}
bool pairIneligible(const IntentForecast& first, const IntentForecast& second, double oldFirst) {
    return !first.capture || !second.capture || first.braking || second.braking
           || first.observation.preferred == Vec3{} || second.observation.preferred == Vec3{}
           || preferredAdvance(first.observation.preferred, first.observation.preferred) < oldFirst;
}
bool tryPair(MotionIntentCache& cache,
             IntentForecastPair pair,
             const AvoidanceIntentSettings& settings,
             AvoidanceIntentResult& result) {
    const auto& first = cache.actors[pair.first];
    const auto& second = cache.actors[pair.second];
    const double oldFirst = preferredAdvance(firstVelocity(first), first.observation.preferred);
    if (pairIneligible(first, second, oldFirst))
        return true;
    // Only this ordered conflict is borrowed; no O(N) edge/source snapshot array.
    // Two immutable owners add O(I1+I2) identifier storage/copy work, plus the
    // existing snapshot/immutable-owner costs. The N ordinary actors and holds
    // were fully admitted before optional copies, so quota refusal preserves them.
    rgn::motion_detail::ControllerCapture firstSource, secondSource;
    if (!firstSource.capture(*first.capture, cache.local, cache.outer.budget().get())
        || !secondSource.capture(*second.capture, cache.local, cache.outer.budget().get()))
        return true;
    IntentForecast candidate(&cache.resource), partner(&cache.resource);
    prepareIntentForecastTrial(candidate, first);
    result.status = AvoidanceIntentStatus::forecastRejected;
    if (!forecastIntentActor(candidate, &*firstSource, cache, settings, result, true))
        return !failed(result);
    const double newFirst = preferredAdvance(firstVelocity(candidate), first.observation.preferred);
    if (newFirst < oldFirst)
        return true;
    const double oldSecond = preferredAdvance(firstVelocity(second), second.observation.preferred);
    // D existing tangent directions, F a bounded rollout, C a full pair oracle:
    // O(D*(F+N*C)) time plus proposal/capture/interruption callback costs. O(P1+P2)
    // trial points/states and O(I1+I2) captures are charged; untouched trajectories
    // are borrowed. Capacity growth/reclamation keep their real additional costs.
    // No additional directions, retries, thresholds or work allowance are added.
    for (std::size_t alternative = 0; alternative < stoppingDetourProposalCount; ++alternative) {
        if (intent_admission_detail::interruption(settings, result))
            return false;
        prepareIntentForecastTrial(partner, second);
        const auto proposal = stoppingDetourCommand(
            partner, second, *secondSource, cache, alternative, settings, result);
        if (failed(result))
            return false;
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            return true;
        if (!proposal.velocity)
            continue;
        const double newSecond = preferredAdvance(*proposal.velocity, second.observation.preferred);
        const bool improves = newFirst > oldFirst || newSecond > oldSecond;
        if (newSecond < oldSecond || !improves)
            continue;
        if (forecastIntentActor(
                partner, &*secondSource, cache, settings, result, true, proposal.velocity)
            && preservesForecastAdvance(candidate, first)
            && preservesForecastAdvance(partner, second)
            && replaceIntentForecastPair(cache, pair, candidate, partner, settings, result))
            return true;
        if (failed(result))
            return false;
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            return true;
    }
    return true;
}
} // namespace
bool improveStoppingPair(MotionIntentCache& cache,
                         IntentForecastPair pair,
                         const AvoidanceIntentSettings& settings,
                         AvoidanceIntentResult& result) {
    if (intent_admission_detail::interruption(settings, result))
        return false;
    if (pair.first >= cache.actors.size() || pair.second >= cache.actors.size()
        || pair.first == pair.second) {
        result.status = AvoidanceIntentStatus::invalidInput;
        result.forecastStatus = PathStatus::invalidRequest;
        return false;
    }
    try {
        if (!tryPair(cache, pair, settings, result))
            return false;
    } catch (const std::bad_alloc&) {
        // The ordinary group owns its terminal holds; no partial replacement.
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
    }
    return !intent_admission_detail::interruption(settings, result);
}
} // namespace rgn::avoidance_detail
