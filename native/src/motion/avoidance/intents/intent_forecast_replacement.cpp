#include <rgn/motion/avoidance/intents/controller_capture.h>
#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <type_traits>
#include <utility>

namespace rgn::avoidance_detail {
namespace {
bool readyTrial(const IntentForecast& trial,
                const IntentForecast& slot,
                const MotionIntentCache& cache) {
    const auto& a = trial.observation;
    const auto& b = slot.observation;
    return trial.id == slot.id && trial.revision == slot.revision && trial.braking == slot.braking
           && trial.plan == slot.plan && a.index == b.index && a.index < cache.commands.size()
           && intent_admission_detail::sameLinearState(a.state, b.state)
           && a.state.forward == b.state.forward && a.state.up == b.state.up
           && a.preferred == b.preferred && intent_admission_detail::sameConfiguration(a, b)
           && trial.points.get_allocator().resource() == &cache.resource
           && trial.states.get_allocator().resource() == &cache.resource
           && slot.points.get_allocator().resource() == &cache.resource
           && slot.states.get_allocator().resource() == &cache.resource && trial.states.size() >= 2
           && trial.points.size() == trial.states.size() && trial.points.front().seconds == 0.
           && trial.points.front().position == a.state.position + a.centerOffset
           && intent_admission_detail::sameLinearState(trial.states.front(), a.state)
           && trial.states.front().forward == a.state.forward
           && trial.states.front().up == a.state.up && trial.states.back().velocity == Vec3{}
           && trial.states.back().acceleration == Vec3{}
           && trial.points.back().position == trial.states.back().position + a.centerOffset;
}
void exchangePayload(IntentForecast& a, IntentForecast& b) noexcept {
    static_assert(std::is_nothrow_swappable_v<IntentControllerCapture>);
    static_assert(std::is_nothrow_swappable_v<std::optional<IntentForecastBounds>>);
    std::swap(a.capture, b.capture);
    std::swap(a.bounds, b.bounds);
    // readyTrial verifies identical resources. No vector move assignment or
    // allocator propagation is needed; immutable identity/observation stay put.
    a.points.swap(b.points);
    a.states.swap(b.states);
}
} // namespace

bool replaceIntentForecastPair(MotionIntentCache& cache,
                               IntentForecastPair pair,
                               IntentForecast& first,
                               IntentForecast& second,
                               const AvoidanceIntentSettings& settings,
                               AvoidanceIntentResult& result) {
    if (intent_admission_detail::interruption(settings, result))
        return false;
    const auto invalid = [&] {
        result.status = AvoidanceIntentStatus::invalidInput;
        result.forecastStatus = PathStatus::invalidRequest;
        return false;
    };
    if (pair.first >= cache.actors.size() || pair.second >= cache.actors.size()
        || pair.first == pair.second || &first == &second
        || !readyTrial(first, cache.actors[pair.first], cache)
        || !readyTrial(second, cache.actors[pair.second], cache))
        return invalid();
    const double oldEnd =
        cache.actors.front().points.empty() ? 0. : cache.actors.front().points.back().seconds;
    for (const auto& actor : cache.actors) {
        if (&actor == &first || &actor == &second || actor.points.size() < 2 || actor.states.empty()
            || actor.points.back().seconds != oldEnd
            || actor.points.back().position != actor.points[actor.points.size() - 2].position
            || !(actor.points.back().seconds > actor.points[actor.points.size() - 2].seconds)
            || actor.states.back().velocity != Vec3{} || actor.states.back().acceleration != Vec3{})
            return invalid();
    }
    if (!certifyIntentPair(first, second, cache.timeStep, settings, result))
        return false;
    for (std::size_t i = 0; i < cache.actors.size(); ++i)
        if (i != pair.first && i != pair.second
            && (!certifyIntentPair(first, cache.actors[i], cache.timeStep, settings, result)
                || !certifyIntentPair(second, cache.actors[i], cache.timeStep, settings, result)))
            return false;
    // Two replacements of a completed N-body group require O(N) pair-oracle
    // invocations and O(N) validation/hold writes, O(1) bookkeeping. Oracle cost
    // includes trajectory lengths, body/support callbacks and shared work quotas.
    // Reserve before exchanging: growth costs O(P1+P2) point copies and transient
    // old/new allocations for the two trials. All are charged to the same ledger.
    // Existing N holds grow in time only: no O(N) point allocations or copies of
    // untouched trajectories. Their certified stationary tails make extension safe.
    // Final exchanges are O(1); allocator/old-controller/owner destruction costs
    // occur outside that block, not hidden in an O(1) reclamation claim.
    static_assert(std::is_nothrow_copy_constructible_v<NavigationTimedPoint>);
    first.points.reserve(first.points.size() + 1);
    second.points.reserve(second.points.size() + 1);
    if (intent_admission_detail::interruption(settings, result))
        return false;
    const double end = std::max({oldEnd,
                                 first.points.back().seconds + double(cache.timeStep),
                                 second.points.back().seconds + double(cache.timeStep)});
    first.points.push_back({first.points.back().position, end});
    second.points.push_back({second.points.back().position, end});
    for (std::size_t i = 0; i < cache.actors.size(); ++i)
        if (i != pair.first && i != pair.second)
            cache.actors[i].points.back().seconds = end;
    exchangePayload(first, cache.actors[pair.first]);
    exchangePayload(second, cache.actors[pair.second]);
    for (const auto i : {pair.first, pair.second})
        cache.commands[cache.actors[i].observation.index] = cache.actors[i].states[1].velocity;
    return true;
}
} // namespace rgn::avoidance_detail
