
#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/axial_body_projection.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <span>

#include "rgn/motion/avoidance/intents/motion_intent_cache.h"
#include "rgn/planning/core/query_options.h"
namespace rgn::avoidance_detail::intent_admission_detail {
bool sameLinearState(const MovementState& a, const MovementState& b) noexcept {
    return a.position == b.position && a.velocity == b.velocity && a.acceleration == b.acceleration
           && a.support == b.support;
}
bool sameConfiguration(const IntentObservation& a, const IntentObservation& b) noexcept {
    return a.profile == b.profile && a.radius == b.radius && a.clearanceRadius == b.clearanceRadius
           && a.centerOffset == b.centerOffset && a.effectiveMaximumSpeed == b.effectiveMaximumSpeed
           && a.stamp == b.stamp && a.support == b.support
           && a.axialProjection == b.axialProjection;
}
bool currentSupport(const IntentObservation& value) {
    return !value.support || value.support->stamp() == value.stamp;
}
namespace {
AvoidanceIntentStatus validateSource(const AvoidanceMotionIntent& source,
                                     const IntentObservation& value) {
    if (!value.state.valid() || !value.preferred.finite()
        || (value.axialProjection
            && (!value.axialProjection->valid()
                || !(value.axialProjection->radius <= value.radius))))
        return AvoidanceIntentStatus::invalidInput;
    if (!currentSupport(value))
        return AvoidanceIntentStatus::stale;
    if (!source.controller)
        return value.state.velocity == Vec3{} && value.state.acceleration == Vec3{}
                       && value.preferred == Vec3{}
                   ? AvoidanceIntentStatus::success
                   : AvoidanceIntentStatus::unsupportedCapability;
    const auto& controller = *source.controller;
    const auto* plan = controller.motionPlan();
    if (!controller.valid() || !plan || plan->segmentCount() != 1 || plan->departure(0)
        || controller.agent().moveOnlyInFacingDirection
        || intentKinematicProfile(controller.agent()) != value.profile)
        return AvoidanceIntentStatus::unsupportedCapability;
    return AvoidanceIntentStatus::success;
}
AvoidanceIntentStatus validateReactiveCommand(IntentRuntime& runtime,
                                              const AvoidanceMotionIntent& source,
                                              const IntentObservation& current) {
    if (source.controller)
        return AvoidanceIntentStatus::success;
    // Ordinary, retained, paced-refusal and deferred publication share this
    // boundary. An unmodelled stationary source must remain stationary even
    // when optional forecasting failed; collision-free motion alone does
    // not satisfy that intention. Reuse admission validation, then inspect
    // the actual prepared velocity. O(1) local work/storage per source, plus
    // runtime and support callback costs; the publication scan remains O(n).
    const auto status = validateSource(source, current);
    if (status != AvoidanceIntentStatus::success)
        return status;
    return runtime.proposed(current.index) == Vec3{} ? AvoidanceIntentStatus::success
                                                     : AvoidanceIntentStatus::unsupportedCapability;
}
} // namespace

bool interruption(const QueryControl& execution, AvoidanceIntentResult& result) {
    const auto status = query_detail::interruptionStatus(execution);
    if (status == PathStatus::success)
        return false;
    result.status = AvoidanceIntentStatus::interrupted;
    result.forecastStatus = status;
    return true;
}
bool interruption(const AvoidanceIntentSettings& settings, AvoidanceIntentResult& result) {
    return interruption(settings.execution, result);
}
bool validateSources(IntentRuntime& runtime,
                     std::span<const AvoidanceMotionIntent> sources,
                     const AvoidanceIntentSettings& settings,
                     AvoidanceIntentResult& result) {
    result.status = AvoidanceIntentStatus::invalidInput;
    if (!intentForecastFunction(settings.forecastAlgorithm)) {
        result.status = AvoidanceIntentStatus::unsupportedCapability;
        return false;
    }
    if (sources.empty() || sources.size() != runtime.size() || !settings.maximumAgents
        || !settings.maximumForecastSteps || !settings.maximumPairChecks || !settings.maximumBytes
        || !std::isfinite(runtime.timeStep()) || runtime.timeStep() <= 0) {
        return false;
    }
    if (sources.size() > settings.maximumAgents) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
        return false;
    }
    // Bounded by maximumAgents; no allocation precedes validation/admission.
    for (std::size_t i = 0; i < sources.size(); ++i) {
        IntentObservation observed;
        result.agent = sources[i].agent;
        if (!runtime.observe(sources[i].agent, observed) || observed.index >= sources.size()) {
            result.status = AvoidanceIntentStatus::invalidInput;
            return false;
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (interruption(settings, result)) {
                return false;
            }
            if (sources[i].agent == sources[j].agent) {
                result.status = AvoidanceIntentStatus::invalidInput;
                return false;
            }
        }
        result.status = validateSource(sources[i], observed);
        if (result.status != AvoidanceIntentStatus::success || interruption(settings, result)) {
            return false;
        }
    }
    result.agent = 0;
    return true;
}
bool sameLimits(const MotionIntentCache& cache,
                const IntentRuntime& runtime,
                std::size_t count,
                const AvoidanceIntentSettings& settings) {
    return cache.timeStep == runtime.timeStep() && cache.actors.size() == count
           && cache.local.maximum() == settings.maximumBytes
           && cache.maximumAgents == settings.maximumAgents
           && cache.maximumSteps == settings.maximumForecastSteps
           && cache.maximumChecks == settings.maximumPairChecks
           && cache.retrySteps == settings.retrySteps
           && cache.forecastAlgorithm == settings.forecastAlgorithm
           && cache.outer.budget() == settings.execution.memoryBudget;
}

bool paced(const MotionIntentCache& cache,
           IntentRuntime& runtime,
           std::span<const AvoidanceMotionIntent> sources,
           const AvoidanceIntentSettings& settings) {
    if (!cache.refusal || !cache.retryRemaining
        || !sameLimits(cache, runtime, sources.size(), settings))
        return false;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        IntentObservation current;
        const auto& source = sources[i];
        const auto& actor = cache.actors[i];
        if (source.agent != actor.id || source.revision != actor.revision
            || !runtime.observe(source.agent, current)
            || !sameConfiguration(current, actor.observation) || !currentSupport(current)
            || (source.controller ? source.controller->motionPlan()->sharedPath() : nullptr)
                   != actor.plan
            || (source.controller && source.controller->isBraking() != actor.braking))
            return false;
    }
    return true;
}
bool publishReactive(IntentRuntime& runtime,
                     std::span<const AvoidanceMotionIntent> sources,
                     const AvoidanceIntentSettings& settings,
                     AvoidanceIntentResult& result,
                     const QueryControl* additional,
                     const bool* currentTransaction) {
    for (const auto& source : sources) {
        if (interruption(settings, result) || (additional && interruption(*additional, result)))
            return false;
        IntentObservation current;
        if (!runtime.observe(source.agent, current) || !currentSupport(current)) {
            result.status = AvoidanceIntentStatus::stale;
            return false;
        }
        const auto status = validateReactiveCommand(runtime, source, current);
        if (status != AvoidanceIntentStatus::success) {
            result.status = status;
            return false;
        }
    }
    if (interruption(settings, result) || (additional && interruption(*additional, result)))
        return false;
    if (currentTransaction && !*currentTransaction) {
        result.status = AvoidanceIntentStatus::stale;
        return false;
    }
    runtime.commitReactive();
    result.admission = AvoidanceAdmission::reactive;
    return true;
}
void retainRefusal(MotionIntentCache& cache, const AvoidanceIntentResult& result) {
    for (auto& actor : cache.actors) {
        // Only the bounded intent/configuration key is retained. A divergent reactive
        // trajectory must never reuse the failed forecast as collision evidence.
        std::pmr::vector<NavigationTimedPoint>{&cache.resource}.swap(actor.points);
        std::pmr::vector<MovementState>{&cache.resource}.swap(actor.states);
        actor.capture.reset();
    }
    cache.refusal = result;
    cache.retryRemaining = cache.retrySteps;
}
// A host may retire a mobile identity once its already certified occupation is
// stationary. Its replacement must occupy the exact same enclosing sphere (or a
// smaller one), with a zero requested velocity. The actual release of acceleration
// is still certified collectively by prepareForecast on this tick.
namespace {
bool sameController(const IntentForecast& actor, const AvoidanceMotionIntent& source) {
    if (!source.controller)
        return !actor.capture;
    return actor.capture && source.controller->motionPlan()->sharedPath() == actor.plan
           && source.controller->agent().domains.values() == actor.capture->agent().domains.values()
           && source.controller->agent().domains.allowsAll()
                  == actor.capture->agent().domains.allowsAll()
           && source.controller->agent().actions.values() == actor.capture->agent().actions.values()
           && source.controller->agent().actions.allowsAll()
                  == actor.capture->agent().actions.allowsAll()
           && source.controller->isBraking() == actor.braking;
}
bool sameTerminalOccupation(const IntentForecast& actor,
                            const IntentObservation& current,
                            const AvoidanceMotionIntent& source,
                            std::size_t cursor) {
    if (actor.states.empty() || (source.controller && current.effectiveMaximumSpeed != 0)
        || current.state.velocity != Vec3{} || current.preferred != Vec3{}
        || current.radius > actor.observation.radius
        || !motion_detail::preservesAxialProjection(
            actor.observation.axialProjection, current.axialProjection, current.radius))
        return false;
    const auto last = actor.states.size() - 1;
    if (cursor < last && last - cursor > 1)
        return false;
    const auto& old = actor.states[std::min(cursor, last)];
    const auto& end = actor.states.back();
    return old.velocity == Vec3{} && old.position == end.position && end.velocity == Vec3{}
           && end.acceleration == Vec3{}
           && current.state.position + current.centerOffset
                  == end.position + actor.observation.centerOffset;
}
} // namespace

bool reusable(MotionIntentCache& cache,
              IntentRuntime& runtime,
              std::span<const AvoidanceMotionIntent> sources,
              const AvoidanceIntentSettings& settings) {
    if (cache.refusal || !sameLimits(cache, runtime, sources.size(), settings))
        return false;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& source = sources[i];
        const auto& actor = cache.actors[i];
        IntentObservation current;
        if (!runtime.observe(source.agent, current) || !currentSupport(current))
            return false;
        if (sameTerminalOccupation(actor, current, source, cache.cursor)) {
            cache.commands[current.index] = {};
            continue;
        }
        if (source.agent != actor.id || source.revision != actor.revision
            || !sameConfiguration(actor.observation, current))
            return false;
        const auto& old = actor.states[std::min(cache.cursor, actor.states.size() - 1)];
        const auto& next = actor.states[std::min(cache.cursor, actor.states.size() - 1)
                                        + (cache.cursor < actor.states.size() - 1 ? 1U : 0U)];
        // This port owns linear motion only. The host's observation frame is bound
        // separately: forecasts may rotate command facing, but never actuate host rotation.
        if (!sameLinearState(current.state, old)
            || current.state.forward != actor.observation.state.forward
            || current.state.up != actor.observation.state.up || current.preferred != next.velocity)
            return false;
        if (!sameController(actor, source))
            return false;
        cache.commands[current.index] = next.velocity;
    }
    return true;
}
bool unchanged(IntentRuntime& runtime, const MotionIntentCache& cache, bool comparePreferred) {
    for (const auto& actor : cache.actors) {
        IntentObservation current;
        if (!runtime.observe(actor.id, current) || !sameConfiguration(current, actor.observation)
            || current.index != actor.observation.index
            || !sameLinearState(current.state, actor.observation.state)
            || current.state.forward != actor.observation.state.forward
            || current.state.up != actor.observation.state.up
            || (comparePreferred && current.preferred != actor.observation.preferred)
            || !currentSupport(current))
            return false;
    }
    return true;
}

bool matchingSources(const MotionIntentCache& cache,
                     std::span<const AvoidanceMotionIntent> sources) {
    if (cache.actors.size() != sources.size())
        return false;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& source = sources[i];
        const auto& actor = cache.actors[i];
        if (source.agent != actor.id || source.revision != actor.revision
            || !sameController(actor, source))
            return false;
    }
    return true;
}

bool unchangedPreparation(const MotionIntentCache& cache,
                          IntentRuntime& runtime,
                          std::span<const AvoidanceMotionIntent> sources,
                          const AvoidanceIntentSettings& settings) {
    return sameLimits(cache, runtime, sources.size(), settings) && unchanged(runtime, cache)
           && matchingSources(cache, sources);
}

} // namespace rgn::avoidance_detail::intent_admission_detail
