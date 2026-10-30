#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/intent_preparation.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_arrival.h>
#include <rgn/motion/avoidance/intents/stopping_detour.h>
#include <rgn/motion/avoidance/intents/stopping_pair_improvement.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <utility>
#include <vector>
namespace rgn::avoidance_detail {
namespace {
bool stoppingBaseline(IntentForecast& actor,
                      const MovementController* source,
                      MotionIntentCache& cache,
                      const AvoidanceIntentSettings& settings,
                      AvoidanceIntentResult& result) {
    auto preferred = actor.observation.preferred;
    if (source) {
        if (!actor.capture && !captureIntentController(actor, cache, *source))
            return false;
        actor.capture->braking(true);
        const auto command = actor.capture->update(actor.observation.state, cache.timeStep);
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
// A positive trial owns a complete certified trajectory. Refinement follows a
// usable source direction, including a full-size reentry refusal; an unavailable
// full command alone does not prove that every smaller command is unavailable.
struct DetourTrial {
    bool accepted{}, refinable{};
};
// A generated first command replaces no state until its complete braking rollout
// and group certificate pass. Optional terrain refusals retain the safe baseline;
// interruptions/quotas keep their original diagnostics for the enclosing transaction.
bool admitDetour(IntentForecast& candidate,
                 const MovementController& source,
                 std::size_t replaced,
                 MotionIntentCache& cache,
                 const AvoidanceIntentSettings& settings,
                 AvoidanceIntentResult& result,
                 Vec3 command) {
    const bool forecast =
        forecastIntentActor(candidate, &source, cache, settings, result, true, command);
    if (forecast)
        return fitsGroup(candidate, replaced, cache, settings, result);
    if (result.status != AvoidanceIntentStatus::budgetExhausted
        && result.status != AvoidanceIntentStatus::interrupted
        && result.forecastStatus == PathStatus::success)
        result.forecastStatus = PathStatus::noPath;
    return false;
}
DetourTrial improveWithDetour(IntentForecast& candidate,
                              const IntentForecast& actor,
                              const MovementController& source,
                              std::size_t replaced,
                              MotionIntentCache& cache,
                              const AvoidanceIntentSettings& settings,
                              AvoidanceIntentResult& result,
                              float velocityScale) {
    bool refinable{};
    for (std::size_t alternative = 0; alternative < stoppingDetourProposalCount; ++alternative) {
        if (intent_admission_detail::interruption(settings, result))
            return {false, refinable};
        resetIntentForecast(candidate);
        const auto proposal = stoppingDetourCommand(
            candidate, actor, source, cache, alternative, settings, result, velocityScale);
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            return {false, refinable};
        refinable = refinable || proposal.refinable;
        if (!proposal.velocity)
            continue;
        if (admitDetour(candidate, source, replaced, cache, settings, result, *proposal.velocity))
            return {true, refinable};
        if (result.status == AvoidanceIntentStatus::budgetExhausted
            || result.status == AvoidanceIntentStatus::interrupted)
            return {false, refinable};
    }
    return {false, refinable};
}
// Borrow/compact the pending indices in place; accepted actors leave this catalog.
// Refusal never replaces the caller's last complete certified group.
bool improveDetourLevel(MotionIntentCache& cache,
                        std::span<const AvoidanceMotionIntent> sources,
                        std::span<std::size_t>& blocked,
                        IntentForecast& candidate,
                        const AvoidanceIntentSettings& settings,
                        AvoidanceIntentResult& result,
                        float velocityScale) {
    std::size_t pending{};
    for (const auto i : blocked) {
        if (intent_admission_detail::interruption(settings, result))
            return false;
        auto& actor = cache.actors[i];
        prepareIntentForecastTrial(candidate, actor);
        result.status = AvoidanceIntentStatus::conflict;
        const auto trial = improveWithDetour(
            candidate, actor, *sources[i].controller, i, cache, settings, result, velocityScale);
        if (trial.accepted)
            std::swap(candidate, actor);
        else if (result.status == AvoidanceIntentStatus::budgetExhausted)
            return true;
        else if (result.status != AvoidanceIntentStatus::conflict
                 && result.forecastStatus != PathStatus::noPath)
            return false;
        else if (trial.refinable && actor.observation.state.velocity == Vec3{}
                 && actor.observation.state.acceleration == Vec3{})
            blocked[pending++] = i;
    }
    blocked = blocked.first(pending);
    return true;
}
// Exact rest plus zero first commands describes a group hold. This O(N) scan
// borrows retained states, allocates nothing and introduces no time/speed threshold.
bool stationaryGroupHold(const MotionIntentCache& cache) {
    return std::ranges::all_of(cache.actors, [](const auto& actor) {
        return actor.observation.state.velocity == Vec3{}
               && actor.observation.state.acceleration == Vec3{}
               && (actor.states.size() <= 1 || actor.states[1].velocity == Vec3{});
    });
}
bool improveBlocked(MotionIntentCache& cache,
                    std::span<const AvoidanceMotionIntent> sources,
                    std::span<std::size_t> blocked,
                    IntentForecast& candidate,
                    const AvoidanceIntentSettings& settings,
                    AvoidanceIntentResult& result) {
    if (!improveDetourLevel(cache, sources, blocked, candidate, settings, result, 1.F))
        return false;
    if (result.status == AvoidanceIntentStatus::budgetExhausted || blocked.empty()
        || !stationaryGroupHold(cache))
        return true;
    // Preserve the complete ordinary/full-detour selection before dyadic search.
    // Only a certified group hold at observed exact rest admits this extension;
    // scaling a moving body's command toward zero is not a feasible dynamics anchor.
    // Secondary catalog before: O(B*D*(F+N*C+T)); after:
    // O(N+K*B*D*(F+N*C+T)), for N actors,
    // B<=N blocked actors, D directions, K representable search levels, F one
    // proposal/capture/rollout and C one full pair certificate. F/C include
    // envelope checks with their bounded projection/lattice repairs as well as
    // terrain, interval and callback costs; T is the caller's cancellation-check
    // cost outside these operations. Common baseline/ordinary ordering is separate.
    // K also stops at the existing shared forecast/pair quotas, never a new limit.
    // In-place compaction adds O(1) bookkeeping: both versions reserve O(N)
    // pending/order index storage, O(P) trial points/states (P the longest retained
    // trial), and O(M)
    // controller identifier storage (M domains/actions), besides the unchanged
    // common cache. Capacity growth, snapshot allocation/
    // destruction and immutable-owner release are included, not claimed O(1).
    float scale = std::midpoint(0.F, 1.F);
    while (scale > 0 && !blocked.empty()) {
        if (!improveDetourLevel(cache, sources, blocked, candidate, settings, result, scale))
            return false;
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            return true;
        const float next = std::midpoint(0.F, scale);
        // Upward rounding may leave the least subnormal unchanged. Do not retry
        // that same numerical level; quotas still bound every generated proposal.
        if (!(next < scale))
            break;
        scale = next;
    }
    return true;
}
bool improveStops(MotionIntentCache& cache,
                  std::pmr::vector<IntentForecastPair>& conflicts,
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
        prepareIntentForecastTrial(candidate, actor);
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
        // A certified stop can coexist with a route command whose braking tail
        // leaves terrain support. It deserves the same optional detour catalog as
        // a body conflict. This is eligibility only: reentry, the complete terrain
        // rollout, every pair certificate and the original shared quotas still
        // decide admission. Keep explicit braking and interruption/error refusals.
        // Classification adds O(1) time/storage per actor; additional trials retain
        // improveBlocked's documented costs, without an asymptotic speedup claim.
        if (!accepted && !actor.braking
            && (result.status == AvoidanceIntentStatus::conflict
                || (result.status == AvoidanceIntentStatus::forecastRejected
                    && result.forecastStatus == PathStatus::noPath)))
            blocked.push_back(i);
        if (!accepted && result.status == AvoidanceIntentStatus::conflict) {
            // Preserve every original ordinary witness before detours replace
            // it. B<=N rejected ordinary trials add O(B) journal storage, charged
            // to the existing resource; amortized O(B) appends include capacity
            // growth. ID resolution scans N slots, O(B*N) time, no host callbacks.
            // Each visited edge uses two cooperative input snapshots; the existing
            // N actor captures remain. Trials and full certificates keep their costs;
            // this is bounded input storage, not a CPU speedup over ordinary mode.
            const auto other =
                std::find_if(cache.actors.begin(), cache.actors.end(), [&](const auto& value) {
                    return value.id == result.otherAgent;
                });
            if (other != cache.actors.end())
                conflicts.push_back({i, static_cast<std::size_t>(other - cache.actors.begin())});
        }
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
    std::pmr::vector<IntentForecastPair> conflicts(&cache.resource);
    if (!improveStops(cache, conflicts, sources, settings, result))
        return result;
    const bool optionalPairs =
        !conflicts.empty() && result.status != AvoidanceIntentStatus::budgetExhausted;
    if (!optionalPairs) {
        std::pmr::vector<IntentForecastPair> unused(&cache.resource);
        unused.swap(conflicts);
    }
    result = completeIntentForecast(cache, settings, result);
    if (result.status != AvoidanceIntentStatus::success || !optionalPairs)
        return result;
    for (const auto pair : conflicts) {
        if (!improveStoppingPair(cache, pair, settings, result))
            return result;
        if (result.status == AvoidanceIntentStatus::budgetExhausted)
            break;
    }
    return successfulIntentForecast(result);
}
} // namespace rgn::avoidance_detail
