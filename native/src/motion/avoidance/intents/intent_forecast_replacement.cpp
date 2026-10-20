#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/schedule/controller_capture.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>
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
    static_assert(std::is_nothrow_swappable_v<rgn::motion_detail::ControllerCapture>);
    static_assert(std::is_nothrow_swappable_v<std::optional<IntentForecastBounds>>);
    std::swap(a.capture, b.capture);
    std::swap(a.bounds, b.bounds);
    // readyTrial verifies identical resources. No vector move assignment or
    // allocator propagation is needed; immutable identity/observation stay put.
    a.points.swap(b.points);
    a.states.swap(b.states);
}
bool selected(std::span<const IntentForecastReplacement> replacements, std::size_t slot) {
    return std::ranges::any_of(replacements,
                               [slot](const auto& entry) { return entry.slot == slot; });
}
bool validReplacements(const MotionIntentCache& cache,
                       std::span<const IntentForecastReplacement> replacements) {
    if (replacements.empty() || replacements.size() > cache.actors.size())
        return false;
    for (std::size_t i = 0; i < replacements.size(); ++i) {
        const auto& entry = replacements[i];
        if (!entry.trial || entry.slot >= cache.actors.size()
            || !readyTrial(*entry.trial, cache.actors[entry.slot], cache))
            return false;
        for (std::size_t j = 0; j < i; ++j)
            if (entry.slot == replacements[j].slot || entry.trial == replacements[j].trial)
                return false;
    }
    return true;
}
std::optional<double> completedGroupEnd(const MotionIntentCache& cache,
                                        std::span<const IntentForecastReplacement> replacements) {
    const double end =
        cache.actors.front().points.empty() ? 0. : cache.actors.front().points.back().seconds;
    for (const auto& actor : cache.actors) {
        for (const auto& entry : replacements)
            if (&actor == entry.trial)
                return std::nullopt;
        if (actor.points.size() < 2 || actor.states.empty() || actor.points.back().seconds != end
            || actor.points.back().position != actor.points[actor.points.size() - 2].position
            || !(actor.points.back().seconds > actor.points[actor.points.size() - 2].seconds)
            || actor.states.back().velocity != Vec3{} || actor.states.back().acceleration != Vec3{})
            return std::nullopt;
    }
    return end;
}
bool certifyReplacements(MotionIntentCache& cache,
                         std::span<const IntentForecastReplacement> replacements,
                         const AvoidanceIntentSettings& settings,
                         AvoidanceIntentResult& result) {
    for (std::size_t i = 0; i < replacements.size(); ++i)
        for (std::size_t j = i + 1; j < replacements.size(); ++j)
            if (!certifyIntentPair(*replacements[i].trial,
                                   *replacements[j].trial,
                                   cache.timeStep,
                                   settings,
                                   result))
                return false;
    for (std::size_t i = 0; i < cache.actors.size(); ++i)
        if (!selected(replacements, i))
            for (const auto& entry : replacements)
                if (!certifyIntentPair(
                        *entry.trial, cache.actors[i], cache.timeStep, settings, result))
                    return false;
    return true;
}
} // namespace

bool replaceIntentForecasts(MotionIntentCache& cache,
                            std::span<const IntentForecastReplacement> replacements,
                            const AvoidanceIntentSettings& settings,
                            AvoidanceIntentResult& result) {
    if (intent_admission_detail::interruption(settings, result))
        return false;
    const auto invalid = [&] {
        result.status = AvoidanceIntentStatus::invalidInput;
        result.forecastStatus = PathStatus::invalidRequest;
        return false;
    };
    if (!validReplacements(cache, replacements))
        return invalid();
    const auto oldEnd = completedGroupEnd(cache, replacements);
    if (!oldEnd)
        return invalid();
    if (!certifyReplacements(cache, replacements, settings, result))
        return false;
    // N completed actors, K ordered trials, P total trial points: validation and
    // membership bookkeeping take O(K^2+N*K), with O(1) auxiliary/retained bookkeeping
    // and no allocations for a lookup table. Certification makes K*(K-1)/2 +
    // K*(N-K) pair-oracle calls; their trajectory lengths, geometry callbacks and
    // shared work charges remain separate. This generalizes the same transaction,
    // not an asymptotic speedup or a CPU-gain claim; K=2 preserves oracle order.
    // Reserving all holds before mutation may copy O(P) points and temporarily
    // overlap old/new trial allocations, all on the same ledgers. Existing N-K
    // stationary holds extend in time only, without point allocation/copying.
    // The final payload/command exchanges take O(K), without allocation/callback;
    // caller-owned old-payload/allocator/controller reclamation costs are excluded.
    static_assert(std::is_nothrow_copy_constructible_v<NavigationTimedPoint>);
    for (const auto& entry : replacements)
        entry.trial->points.reserve(entry.trial->points.size() + 1);
    if (intent_admission_detail::interruption(settings, result))
        return false;
    double end = *oldEnd;
    for (const auto& entry : replacements)
        end = std::max(end, entry.trial->points.back().seconds + double(cache.timeStep));
    for (const auto& entry : replacements)
        entry.trial->points.push_back({entry.trial->points.back().position, end});
    for (std::size_t i = 0; i < cache.actors.size(); ++i)
        if (!selected(replacements, i))
            cache.actors[i].points.back().seconds = end;
    for (const auto& entry : replacements)
        exchangePayload(*entry.trial, cache.actors[entry.slot]);
    for (const auto& entry : replacements) {
        const auto& actor = cache.actors[entry.slot];
        cache.commands[actor.observation.index] = actor.states[1].velocity;
    }
    return true;
}
bool replaceIntentForecastPair(MotionIntentCache& cache,
                               IntentForecastPair pair,
                               IntentForecast& first,
                               IntentForecast& second,
                               const AvoidanceIntentSettings& settings,
                               AvoidanceIntentResult& result) {
    // Ordered adapter: fixed two-entry stack storage, O(1) preparation and no
    // allocation/callback. The shared transaction owns validation and mutation.
    const std::array replacements{IntentForecastReplacement{pair.first, &first},
                                  IntentForecastReplacement{pair.second, &second}};
    return replaceIntentForecasts(cache, replacements, settings, result);
}
} // namespace rgn::avoidance_detail
