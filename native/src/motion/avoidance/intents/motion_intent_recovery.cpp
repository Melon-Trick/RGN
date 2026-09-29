
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_step.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <span>
#include <utility>
namespace beyond_the_stars::avoidance_detail {
using namespace intent_admission_detail;

std::shared_ptr<MotionIntentCache> IntentStep::prepareRecovery(bool reusedPreparation) {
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
                return {};
            scratch->actors.emplace_back(&scratch->resource);
            auto& actor = scratch->actors.back();
            actor.id = source.agent;
            actor.revision = source.revision;
            actor.braking = source.controller && source.controller->isBraking();
            if (!runtime.observe(source.agent, actor.observation))
                return {};
            actor.plan =
                source.controller ? source.controller->motionPlan()->sharedPath() : nullptr;
            scratch->commands[actor.observation.index] = actor.observation.preferred;
        }
        result = forecastIntents(*scratch, sources, settings);
    }

    return scratch;
}
AvoidanceIntentResult IntentStep::publishRecovery(std::shared_ptr<MotionIntentCache> scratch,
                                                  bool reusedPreparation) {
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
        result.admission =
            reusedPreparation ? AvoidanceAdmission::retainedForecast : AvoidanceAdmission::forecast;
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
}
} // namespace beyond_the_stars::avoidance_detail
