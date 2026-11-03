#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/intent_step.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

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
        const auto velocity = runtime.proposed(observed.index);
        // A zero preference is not a stationary command: reciprocal projection
        // can still nudge a resting neighbour. A null controller promises fixed
        // occupation, so such a proposal needs a certified replacement too.
        // Adds O(1) scalar work per visited source, O(n) over this existing pass,
        // with O(1) extra storage. Runtime callbacks, support checks and bounded
        // forecasting retain their own costs; this is no O(1) forecast claim.
        needsForecast = (!source.controller && velocity != Vec3{})
                        || !preservesRequestedVelocityChange(
                            observed.state.velocity, observed.preferred, velocity);
        if (!needsForecast && source.controller) {
            // The host certificate can cover wider support than the controller's
            // retained route. Screen every heading over the user's preview
            // distance before admitting a state that can no longer resume tracking.
            // Equality with the requested velocity is not a continuation certificate:
            // bounded jerk can retain lateral momentum towards a support boundary.
            // At most one support query per visited controller: O(n) queries,
            // O(1) auxiliary storage, excluding oracle and bounded forecast costs.
            const auto* plan = source.controller->motionPlan();
            if (plan && plan->constraint()) {
                const auto end = observed.state.position
                                 + velocity.normalized(0)
                                       * motion_detail::ControllerIntentAccess::lookAheadDistance(
                                           *source.controller);
                needsForecast = !plan->constraint()->permitsSegment(
                    observed.state.position, end, plan->clearanceRadius());
            }
        }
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
