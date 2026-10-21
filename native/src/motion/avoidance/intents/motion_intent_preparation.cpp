
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_preparation.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <atomic>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <thread>
#include <utility>

#include "rgn/motion/avoidance/intents/motion_intent_cache.h"
#include "rgn/world/geometry/trajectory_constraint.h"
#include "rgn/world/geometry/trajectory_constraint_execution.h"
namespace rgn::avoidance_detail {
using namespace intent_admission_detail;

namespace {
bool prepareInitialCommands(MotionIntentCache& cache,
                            IntentRuntime& runtime,
                            std::span<const AvoidanceMotionIntent> sources,
                            const AvoidanceIntentSettings& settings) {
    if (!unchangedPreparation(cache, runtime, sources, settings))
        return false;
    // The successful producer owns a nonempty state trace per captured actor.
    // Revalidate INPUT preferences, then select its certified OUTPUT at step zero.
    // For N actors and I controller identifier entries: O(N+I) own validation/
    // selection work, O(1) auxiliary/retained storage, no allocation. Observation
    // and terrain-stamp callbacks retain their own costs. This is a read-set fix,
    // not an asymptotic/CPU optimization. Suffix replay keeps its separate exact
    // next-command contract; every publication still recertifies actual physics.
    for (const auto& actor : cache.actors)
        cache.commands[actor.observation.index] =
            actor.states[actor.states.size() > 1 ? 1U : 0U].velocity;
    return true;
}
bool workerCapable(const TrajectoryConstraint* support) {
    if (!support)
        return true;
    const auto* capability = dynamic_cast<const ConcurrentTrajectoryQueries*>(support);
    return capability && capability->concurrentTrajectoryQueries();
}
// Preflight before private allocation. The retained graph is checked again after
// capture: an observation callback may return a different support on the next call.
bool workerSourcesCapable(IntentRuntime& runtime,
                          std::span<const AvoidanceMotionIntent> sources,
                          AvoidanceIntentResult& result) {
    for (const auto& source : sources) {
        IntentObservation observation;
        if (!runtime.observe(source.agent, observation))
            return false;
        if (!workerCapable(observation.support.get())
            || (source.controller
                && !workerCapable(source.controller->motionPlan()->constraint()))) {
            result.status = AvoidanceIntentStatus::unsupportedCapability;
            return false;
        }
    }
    return true;
}
} // namespace
void IntentPreparation::account(const AvoidanceIntentSettings& settings) {
    auto& work = *this;
    const auto count = settings.execution.runtimeCancellationFlags.size();
    using Flag = std::shared_ptr<const std::atomic_bool>;
    if (count > (std::numeric_limits<std::size_t>::max() - sizeof(IntentPreparation)
                 - sizeof(PreparedAvoidanceIntents))
                    / sizeof(Flag))
        throw foundation_detail::MemoryBudgetExceeded{};
    const auto bytes =
        sizeof(IntentPreparation) + sizeof(PreparedAvoidanceIntents) + count * sizeof(Flag);
    auto local = work.cache_->local.tryReserve(bytes);
    if (!local)
        throw foundation_detail::MemoryBudgetExceeded{};
    work.localCapture_ = std::move(*local);
    // The owning shared allocation already charges sizeof(work) on the outer ledger.
    if (work.cache_->outer.budget()) {
        auto shared = work.cache_->outer.budget()->tryReserve(sizeof(PreparedAvoidanceIntents)
                                                              + count * sizeof(Flag));
        if (!shared)
            throw foundation_detail::MemoryBudgetExceeded{};
        work.sharedCapture_ = std::move(*shared);
    }
    work.settings_ = settings;
}
bool IntentPreparation::captureSources(IntentRuntime& runtime,
                                       std::span<const AvoidanceMotionIntent> sources,
                                       const AvoidanceIntentSettings& settings,
                                       bool forWorker,
                                       AvoidanceIntentResult& result) {
    cache_->actors.reserve(sources.size());
    cache_->commands.resize(sources.size());
    sources_.reserve(sources.size());
    for (const auto& source : sources) {
        if (interruption(settings, result))
            return false;
        cache_->actors.emplace_back(&cache_->resource);
        auto& actor = cache_->actors.back();
        actor.id = source.agent;
        actor.revision = source.revision;
        actor.braking = source.controller && source.controller->isBraking();
        if (!runtime.observe(source.agent, actor.observation))
            return false;
        actor.plan = source.controller ? source.controller->motionPlan()->sharedPath() : nullptr;
        if (source.controller && !captureIntentController(actor, *cache_, *source.controller)) {
            result.status = AvoidanceIntentStatus::unsupportedCapability;
            return false;
        }
        // Admit the graph actually retained, not only the earlier observation.
        if (forWorker
            && (!workerCapable(actor.observation.support.get())
                || (actor.capture && !workerCapable(actor.capture->motionPlan()->constraint())))) {
            result.status = AvoidanceIntentStatus::unsupportedCapability;
            return false;
        }
        cache_->commands[actor.observation.index] = actor.observation.preferred;
        sources_.push_back({actor.id, actor.capture ? &*actor.capture : nullptr, actor.revision});
    }
    if (!unchanged(runtime, *cache_)) {
        result.status = AvoidanceIntentStatus::stale;
        return false;
    }
    return true;
}
bool IntentPreparation::captureControllerCommands(IntentRuntime& runtime,
                                                  const AvoidanceIntentSettings& settings,
                                                  AvoidanceIntentResult& result) {
    for (auto& actor : cache_->actors) {
        if (interruption(settings, result))
            return false;
        if (!actor.capture)
            continue;
        const auto command = actor.capture->update(actor.observation.state, cache_->timeStep);
        if (!command.valid) {
            result.status = AvoidanceIntentStatus::forecastRejected;
            return false;
        }
        actor.observation.preferred = command.desiredVelocity;
        cache_->commands[actor.observation.index] = command.desiredVelocity;
    }
    if (!unchanged(runtime, *cache_, false)) {
        result.status = AvoidanceIntentStatus::stale;
        return false;
    }
    return true;
}
IntentCapture captureIntentPreparation(IntentRuntime& runtime,
                                       std::span<const AvoidanceMotionIntent> sources,
                                       const AvoidanceIntentSettings& settings,
                                       bool forWorker,
                                       IntentCaptureStart start) {
    IntentCapture capture;
    auto& result = capture.result;
    result.status = AvoidanceIntentStatus::invalidInput;
    try {
        if (interruption(settings, result) || !validateSources(runtime, sources, settings, result))
            return capture;
        if (forWorker && !workerSourcesCapable(runtime, sources, result))
            return capture;
        if (settings.maximumBytes < sizeof(MotionIntentCache) + sizeof(IntentPreparation)
                                        + sizeof(PreparedAvoidanceIntents))
            throw foundation_detail::MemoryBudgetExceeded{};
        auto cache = std::allocate_shared<MotionIntentCache>(
            foundation_detail::SharedBudgetAllocator<MotionIntentCache>(
                settings.execution.memoryBudget.get()),
            settings,
            runtime.timeStep());
        auto work = std::allocate_shared<IntentPreparation>(
            foundation_detail::SharedBudgetAllocator<IntentPreparation>(
                settings.execution.memoryBudget.get()),
            cache);
        work->account(settings);
        if (!work->captureSources(runtime, sources, settings, forWorker, result))
            return capture;
        if (start == IntentCaptureStart::controllerObservation
            && !work->captureControllerCommands(runtime, settings, result))
            return capture;
        if (interruption(settings, result))
            return capture;
        work->workerAllowed_ = forWorker;
        result.status = AvoidanceIntentStatus::success;
        result.retainedBytes = cache->local.used();
        work->result_ = result;
        capture.work = std::move(work);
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
    return capture;
}
void executeIntentPreparation(IntentPreparation& work) {
    if (work.started_.exchange(true, std::memory_order_acq_rel))
        return;
    struct Completion {
        std::atomic_bool& completed;
        explicit Completion(std::atomic_bool& value) : completed(value) {}
        Completion(const Completion&) = delete;
        Completion& operator=(const Completion&) = delete;
        Completion(Completion&&) = delete;
        Completion& operator=(Completion&&) = delete;
        ~Completion() {
            completed.store(true, std::memory_order_release);
        }
    } completion{work.completed_};
    if (!work.workerAllowed_ && work.owner_ != std::this_thread::get_id()) {
        work.result_.status = AvoidanceIntentStatus::unsupportedCapability;
        return;
    }
    try {
        if (interruption(work.settings_, work.result_))
            return;
        work.result_ = forecastIntents(*work.cache_, work.sources_, work.settings_);
        if (interruption(work.settings_, work.result_))
            return;
        for (const auto& actor : work.cache_->actors)
            if (!currentSupport(actor.observation)) {
                work.result_.status = AvoidanceIntentStatus::stale;
                return;
            }
        work.result_.retainedBytes = work.cache_->local.used();
    } catch (const std::bad_alloc&) {
        work.result_.status = AvoidanceIntentStatus::budgetExhausted;
        work.result_.forecastStatus = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        work.result_.status = AvoidanceIntentStatus::budgetExhausted;
        work.result_.forecastStatus = PathStatus::budgetExceeded;
    } catch (...) {
        work.result_.status = AvoidanceIntentStatus::invalidInput;
        work.result_.forecastStatus = PathStatus::invalidRequest;
    }
}
bool MotionIntentAdmission::retainPrepared(IntentPreparation& work) {
    // Transfer only private prepared data on the capture owner. The first real step
    // revalidates every live source, actual state, preference and support before use.
    if (work.requiredStep_ || work.owner_ != std::this_thread::get_id() || !work.ready()
        || work.adopted_ || work.result_.status != AvoidanceIntentStatus::success || !work.cache_)
        return false;
    AvoidanceIntentResult result;
    if (interruption(work.settings_, result))
        return false;
    work.cache_->cursor = 0;
    prepared_ = work.cache_;
    work.adopted_ = true;
    return true;
}
AvoidanceIntentResult
MotionIntentAdmission::adoptPrepared(IntentPreparation& work,
                                     IntentRuntime& runtime,
                                     std::span<const AvoidanceMotionIntent> sources,
                                     const AvoidanceIntentSettings& settings,
                                     std::size_t elapsedSteps) {
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::invalidInput;
    if (work.owner_ != std::this_thread::get_id()
        || !work.completed_.load(std::memory_order_acquire))
        return result;
    result = work.result_;
    result.admission = AvoidanceAdmission::none;
    try {
        if (work.requiredStep_ || work.adopted_ || !work.cache_) {
            result.status = AvoidanceIntentStatus::invalidInput;
            return result;
        }
        if (interruption(work.settings_, result) || interruption(settings, result)
            || result.status != AvoidanceIntentStatus::success)
            return result;
        if (!validateSources(runtime, sources, settings, result))
            return result;
        work.cache_->cursor = elapsedSteps;
        const bool current = elapsedSteps == 0
                                 ? prepareInitialCommands(*work.cache_, runtime, sources, settings)
                                 : reusable(*work.cache_, runtime, sources, settings);
        if (!current) {
            result.status = AvoidanceIntentStatus::stale;
            return result;
        }
        result.reactive = runtime.prepareForecast(work.cache_->commands);
        if (result.reactive.status != AvoidanceStepStatus::success) {
            result.status = AvoidanceIntentStatus::physicalRejected;
            return result;
        }
        if (!publishReactive(runtime, sources, settings, result, &work.settings_.execution))
            return result;
        if (work.cache_->cursor < work.cache_->maximumSteps)
            ++work.cache_->cursor;
        cache_ = work.cache_;
        work.adopted_ = true;
        result.admission = AvoidanceAdmission::forecast;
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
    return result;
}
} // namespace rgn::avoidance_detail
