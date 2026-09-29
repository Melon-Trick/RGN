
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/vector_precision.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>

namespace beyond_the_stars::avoidance_detail {
namespace {
bool sameLinearState(const MovementState& a, const MovementState& b) {
    return a.position == b.position && a.velocity == b.velocity && a.acceleration == b.acceleration
           && a.support == b.support;
}
bool sameConfiguration(const IntentObservation& a, const IntentObservation& b) {
    return a.profile == b.profile && a.radius == b.radius && a.clearanceRadius == b.clearanceRadius
           && a.centerOffset == b.centerOffset && a.effectiveMaximumSpeed == b.effectiveMaximumSpeed
           && a.stamp == b.stamp && a.support == b.support;
}
bool currentSupport(const IntentObservation& value) {
    return !value.support || value.support->stamp() == value.stamp;
}
AvoidanceIntentStatus validateSource(const AvoidanceMotionIntent& source,
                                     const IntentObservation& value) {
    if (!value.state.valid() || !value.preferred.finite())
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
bool interruption(const AvoidanceIntentSettings& settings, AvoidanceIntentResult& result) {
    const auto status = query_detail::interruptionStatus(settings.execution);
    if (status == PathStatus::success)
        return false;
    result.status = AvoidanceIntentStatus::interrupted;
    result.forecastStatus = status;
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
                     AvoidanceIntentResult& result) {
    for (const auto& source : sources) {
        if (interruption(settings, result))
            return false;
        IntentObservation current;
        if (!runtime.observe(source.agent, current) || !currentSupport(current)) {
            result.status = AvoidanceIntentStatus::stale;
            return false;
        }
    }
    if (interruption(settings, result))
        return false;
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
        actor.snapshot.reset();
        actor.localCapture = {};
        actor.sharedCapture = {};
    }
    cache.refusal = result;
    cache.retryRemaining = cache.retrySteps;
}
// A host may retire a mobile identity once its already certified occupation is
// stationary. Its replacement must occupy the exact same enclosing sphere (or a
// smaller one), with a zero requested velocity. The actual release of acceleration
// is still certified collectively by prepareForecast on this tick.
bool sameTerminalOccupation(const IntentForecast& actor,
                            const IntentObservation& current,
                            const AvoidanceMotionIntent& source,
                            std::size_t cursor) {
    if (actor.states.empty() || (source.controller && current.effectiveMaximumSpeed != 0)
        || current.state.velocity != Vec3{} || current.preferred != Vec3{}
        || current.radius > actor.observation.radius)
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
        if (source.controller) {
            if (!actor.snapshot || source.controller->motionPlan()->sharedPath() != actor.plan
                || source.controller->agent().domains.values()
                       != actor.snapshot->agent().domains.values()
                || source.controller->agent().domains.allowsAll()
                       != actor.snapshot->agent().domains.allowsAll()
                || source.controller->agent().actions.values()
                       != actor.snapshot->agent().actions.values()
                || source.controller->agent().actions.allowsAll()
                       != actor.snapshot->agent().actions.allowsAll()
                || source.controller->isBraking() != actor.snapshot->isBraking())
                return false;
        } else if (actor.snapshot)
            return false;
        cache.commands[current.index] = next.velocity;
    }
    return true;
}
bool unchanged(IntentRuntime& runtime, const MotionIntentCache& cache) {
    for (const auto& actor : cache.actors) {
        IntentObservation current;
        if (!runtime.observe(actor.id, current) || !sameConfiguration(current, actor.observation)
            || current.index != actor.observation.index
            || !sameLinearState(current.state, actor.observation.state)
            || current.state.forward != actor.observation.state.forward
            || current.state.up != actor.observation.state.up
            || current.preferred != actor.observation.preferred || !currentSupport(current))
            return false;
    }
    return true;
}
} // namespace

MotionIntentAdmission::MotionIntentAdmission() = default;
MotionIntentAdmission::~MotionIntentAdmission() = default;
AvoidanceIntentResult MotionIntentAdmission::step(IntentRuntime& runtime,
                                                  std::span<const AvoidanceMotionIntent> sources,
                                                  const AvoidanceIntentSettings& settings) {
    AvoidanceIntentResult result;
    bool reactivePrepared = false;
    result.status = AvoidanceIntentStatus::invalidInput;
    try {
        if (interruption(settings, result)) {
            cache_.reset();
            return result;
        }
        if (sources.empty() || sources.size() != runtime.size() || !settings.maximumAgents
            || !settings.maximumForecastSteps || !settings.maximumPairChecks
            || !settings.maximumBytes || !std::isfinite(runtime.timeStep())
            || runtime.timeStep() <= 0) {
            cache_.reset();
            return result;
        }
        if (sources.size() > settings.maximumAgents) {
            cache_.reset();
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return result;
        }
        // Bounded by maximumAgents; no allocation precedes validation/admission.
        for (std::size_t i = 0; i < sources.size(); ++i) {
            IntentObservation observed;
            result.agent = sources[i].agent;
            if (!runtime.observe(sources[i].agent, observed) || observed.index >= sources.size()) {
                cache_.reset();
                result.status = AvoidanceIntentStatus::invalidInput;
                return result;
            }
            for (std::size_t j = 0; j < i; ++j) {
                if (interruption(settings, result)) {
                    cache_.reset();
                    return result;
                }
                if (sources[i].agent == sources[j].agent) {
                    cache_.reset();
                    result.status = AvoidanceIntentStatus::invalidInput;
                    return result;
                }
            }
            result.status = validateSource(sources[i], observed);
            if (result.status != AvoidanceIntentStatus::success || interruption(settings, result)) {
                cache_.reset();
                return result;
            }
        }
        result.agent = 0;
        if (cache_ && reusable(*cache_, runtime, sources, settings)) {
            if (interruption(settings, result))
                return result;
            result.reactive = runtime.prepareForecast(cache_->commands);
            if (result.reactive.status == AvoidanceStepStatus::success) {
                if (interruption(settings, result)) {
                    cache_.reset();
                    return result;
                }
                if (!publishReactive(runtime, sources, settings, result)) {
                    cache_.reset();
                    return result;
                }
                if (cache_->cursor < cache_->maximumSteps)
                    ++cache_->cursor;
                result.admission = AvoidanceAdmission::retainedForecast;
                result.status = AvoidanceIntentStatus::success;
                result.forecastStatus = PathStatus::success;
                result.retainedBytes = cache_->local.used();
            } else {
                result.status = AvoidanceIntentStatus::physicalRejected;
                cache_.reset();
            }
            return result;
        }
        const bool retryPaced = cache_ && paced(*cache_, runtime, sources, settings);
        if (!retryPaced)
            cache_.reset();
        const auto reactive = runtime.prepareReactive();
        result.reactive = reactive;
        reactivePrepared = reactive.status == AvoidanceStepStatus::success;
        if (retryPaced && reactivePrepared) {
            result = *cache_->refusal;
            result.reactive = reactive;
            result.forecastSteps = result.pairChecks = 0;
            result.reusedRefusal = true;
            result.retainedBytes = cache_->local.used();
            if (publishReactive(runtime, sources, settings, result))
                --cache_->retryRemaining;
            else
                cache_.reset();
            return result;
        }
        cache_.reset();
        bool needsForecast = reactive.status != AvoidanceStepStatus::success;
        for (const auto& source : sources) {
            if (needsForecast)
                break;
            IntentObservation observed;
            if (!runtime.observe(source.agent, observed))
                return result;
            const auto requested = observed.preferred - observed.state.velocity;
            const auto selected = runtime.proposed(observed.index) - observed.state.velocity;
            needsForecast =
                needsForecast
                || (requested != Vec3{} && geometry_detail::dotWide(requested, selected) <= 0.);
        }
        if (!needsForecast) {
            if (interruption(settings, result))
                return result;
            if (!publishReactive(runtime, sources, settings, result))
                return result;
            result.admission = AvoidanceAdmission::reactive;
            result.status = AvoidanceIntentStatus::notRequested;
            result.reactive = reactive;
            return result;
        }
        if (settings.maximumBytes < sizeof(MotionIntentCache))
            throw foundation_detail::MemoryBudgetExceeded{};
        auto scratch = std::allocate_shared<MotionIntentCache>(
            foundation_detail::SharedBudgetAllocator<MotionIntentCache>(
                settings.execution.memoryBudget.get()),
            settings,
            runtime.timeStep());
        scratch->actors.reserve(sources.size());
        scratch->commands.resize(sources.size());
        for (const auto& source : sources) {
            if (interruption(settings, result))
                return result;
            scratch->actors.emplace_back(&scratch->resource);
            auto& actor = scratch->actors.back();
            actor.id = source.agent;
            actor.revision = source.revision;
            actor.braking = source.controller && source.controller->isBraking();
            if (!runtime.observe(source.agent, actor.observation))
                return result;
            actor.plan =
                source.controller ? source.controller->motionPlan()->sharedPath() : nullptr;
            scratch->commands[actor.observation.index] = actor.observation.preferred;
        }
        result = forecastIntents(*scratch, sources, settings);
        result.reactive = reactive;
        if (interruption(settings, result))
            return result;
        if (!unchanged(runtime, *scratch)) {
            result.status = AvoidanceIntentStatus::stale;
            return result;
        }
        if (result.status == AvoidanceIntentStatus::success) {
            // The runtime replaces the staged candidate before its final host certificate.
            // An exception must never publish it under the previous reactive certificate.
            // The catch path reads this; overwrittenCandidateExceptionIsAtomic covers it.
            // NOLINTNEXTLINE(clang-analyzer-deadcode.DeadStores)
            reactivePrepared = false;
            result.reactive = runtime.prepareForecast(scratch->commands);
            if (result.reactive.status != AvoidanceStepStatus::success) {
                result.status = AvoidanceIntentStatus::physicalRejected;
                return result;
            }
            if (interruption(settings, result))
                return result;
            if (!publishReactive(runtime, sources, settings, result))
                return result;
            scratch->cursor = 1;
            result.retainedBytes = scratch->local.used();
            cache_ = std::move(scratch);
            result.admission = AvoidanceAdmission::forecast;
        } else if (reactive.status == AvoidanceStepStatus::success
                   && (result.status == AvoidanceIntentStatus::forecastRejected
                       || result.status == AvoidanceIntentStatus::conflict
                       || result.status == AvoidanceIntentStatus::budgetExhausted
                       || result.status == AvoidanceIntentStatus::unsupportedCapability)) {
            // Explicit composition: the independently certified reactive candidate remains
            // staged, and its publication does not relabel the failed forecast as success.
            if (settings.retrySteps) {
                retainRefusal(*scratch, result);
                result.retainedBytes = scratch->local.used();
                cache_ = std::move(scratch);
            }
            if (!publishReactive(runtime, sources, settings, result))
                cache_.reset();
        }
        return result;
    } catch (const std::bad_alloc&) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
    } catch (...) {
        result.status = AvoidanceIntentStatus::invalidInput;
        result.forecastStatus = PathStatus::invalidRequest;
    }
    cache_.reset();
    result.admission = AvoidanceAdmission::none;
    if (reactivePrepared && result.status == AvoidanceIntentStatus::budgetExhausted) {
        try {
            static_cast<void>(publishReactive(runtime, sources, settings, result));
        } catch (...) {
            result.status = AvoidanceIntentStatus::invalidInput;
        }
    }
    return result;
}
} // namespace beyond_the_stars::avoidance_detail
