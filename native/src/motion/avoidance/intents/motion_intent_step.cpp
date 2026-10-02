#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/intent_step.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/vector_precision.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
namespace rgn::avoidance_detail {
using namespace intent_admission_detail;

AvoidanceIntentResult IntentStep::reuseActive() {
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
AvoidanceIntentResult IntentStep::reuseRefusal() {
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
std::optional<bool> IntentStep::needsRecovery() {
    bool needsForecast = reactive.status != AvoidanceStepStatus::success
                         || intentForecastRequired(settings.forecastAlgorithm, sources);
    for (const auto& source : sources) {
        if (needsForecast)
            break;
        IntentObservation observed;
        if (!runtime.observe(source.agent, observed))
            return std::nullopt;
        const auto requested = observed.preferred - observed.state.velocity;
        const auto selected = runtime.proposed(observed.index) - observed.state.velocity;
        needsForecast =
            needsForecast
            || (requested != Vec3{} && geometry_detail::dotWide(requested, selected) <= 0.);
    }

    return needsForecast;
}
AvoidanceIntentResult IntentStep::publishOrdinary(bool preparedCurrent) {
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
} // namespace rgn::avoidance_detail
