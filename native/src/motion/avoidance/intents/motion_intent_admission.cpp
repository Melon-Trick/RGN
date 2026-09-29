
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/vector_precision.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>

#include "beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h"
namespace beyond_the_stars::avoidance_detail {
using namespace intent_admission_detail;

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
        if (!validateSources(runtime, sources, settings, result)) {
            cache_.reset();
            return result;
        }

        const bool preparedCurrent = prepared_ && reusable(*prepared_, runtime, sources, settings);
        if (!preparedCurrent)
            prepared_.reset();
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
            bool followsPrepared = preparedCurrent;
            if (followsPrepared)
                for (const auto& actor : prepared_->actors)
                    followsPrepared = followsPrepared
                                      && runtime.proposed(actor.observation.index)
                                             == prepared_->commands[actor.observation.index];
            if (interruption(settings, result))
                return result;
            if (!publishReactive(runtime, sources, settings, result))
                return result;
            result.admission = AvoidanceAdmission::reactive;
            result.status = AvoidanceIntentStatus::notRequested;
            result.reactive = reactive;
            if (followsPrepared) {
                if (prepared_->cursor < prepared_->maximumSteps)
                    ++prepared_->cursor;
            } else
                prepared_.reset();
            return result;
        }
        const bool reusedPreparation = preparedCurrent;
        std::shared_ptr<MotionIntentCache> scratch;
        if (reusedPreparation) {
            scratch = std::move(prepared_);
            result.status = AvoidanceIntentStatus::success;
            result.forecastStatus = PathStatus::success;
        } else {
            if (settings.maximumBytes < sizeof(MotionIntentCache))
                throw foundation_detail::MemoryBudgetExceeded{};
            scratch = std::allocate_shared<MotionIntentCache>(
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
        }
        result.reactive = reactive;
        if (interruption(settings, result))
            return result;
        if (!reusedPreparation && !unchanged(runtime, *scratch)) {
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
            if (scratch->cursor < scratch->maximumSteps)
                ++scratch->cursor;
            result.retainedBytes = scratch->local.used();
            cache_ = std::move(scratch);
            result.admission = reusedPreparation ? AvoidanceAdmission::retainedForecast
                                                 : AvoidanceAdmission::forecast;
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
