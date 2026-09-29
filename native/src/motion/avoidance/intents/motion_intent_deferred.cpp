#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_step.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <new>
#include <span>
#include <stdexcept>
#include <thread>
#include <utility>

namespace beyond_the_stars::avoidance_detail {
using namespace intent_admission_detail;

void MotionIntentAdmission::invalidatePending() noexcept {
    if (auto work = pending_.lock())
        work->current_ = false;
    pending_.reset();
}
IntentCapture MotionIntentAdmission::begin(IntentRuntime& runtime,
                                           std::span<const AvoidanceMotionIntent> sources,
                                           const AvoidanceIntentSettings& settings,
                                           bool forWorker) {
    invalidatePending();
    IntentCapture capture;
    capture.result =
        IntentStep(runtime, sources, settings, cache_, prepared_).run(&capture, forWorker);
    if (capture.work)
        pending_ = capture.work;
    return capture;
}
AvoidanceIntentResult IntentStep::captureRecovery(IntentCapture& deferred, bool forWorker) {
    auto captured = captureIntentPreparation(runtime, sources, settings, forWorker);
    result = captured.result;
    result.reactive = reactive;
    if (!captured.work) {
        if (reactivePrepared && result.status == AvoidanceIntentStatus::budgetExhausted)
            static_cast<void>(publishReactive(runtime, sources, settings, result));
        return result;
    }
    auto& work = *captured.work;
    if (reactive.status == AvoidanceStepStatus::success) {
        work.reactiveCommands_.resize(sources.size());
        for (std::size_t i = 0; i < sources.size(); ++i)
            work.reactiveCommands_[i] = runtime.proposed(i);
    }
    work.requiredStep_ = true;
    work.reactive_ = reactive;
    result.retainedBytes = work.cache_->local.used();
    work.result_ = result;
    deferred.work = std::move(captured.work);
    return result;
}
AvoidanceIntentResult MotionIntentAdmission::finish(IntentPreparation& work,
                                                    IntentRuntime& runtime,
                                                    std::span<const AvoidanceMotionIntent> sources,
                                                    const AvoidanceIntentSettings& settings) {
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::invalidInput;
    if (!work.requiredStep_ || work.adopted_ || work.owner_ != std::this_thread::get_id()
        || !work.ready())
        return result;
    if (!work.current_ || pending_.lock().get() != &work) {
        result.status = AvoidanceIntentStatus::stale;
        return result;
    }
    // Completion consumes this required step even if its final certificate refuses.
    // Its owner token remains live during callbacks so mutation can invalidate it.
    work.adopted_ = true;
    result = IntentStep(runtime, sources, settings, cache_, prepared_).complete(work);
    pending_.reset();
    return result;
}
AvoidanceIntentResult IntentStep::complete(IntentPreparation& work) {
    result = work.result_;
    reactive = work.reactive_;
    additionalControl = &work.settings_.execution;
    currentTransaction = &work.current_;
    try {
        if (interruption(settings, result) || interruption(*additionalControl, result))
            return result;
        // Validation writes a success status, so preserve the actual worker outcome.
        const auto forecast = result;
        if (!validateSources(runtime, sources, settings, result))
            return result;
        result = forecast;
        if (!sameLimits(*work.cache_, runtime, sources.size(), settings)
            || !unchanged(runtime, *work.cache_) || !matchingSources(*work.cache_, sources)
            || !work.current_) {
            result.status = AvoidanceIntentStatus::stale;
            return result;
        }
        if (allowsReactiveFallback(result.status)
            && reactive.status == AvoidanceStepStatus::success) {
            const auto certificate = runtime.prepareForecast(work.reactiveCommands_);
            if (certificate.status != AvoidanceStepStatus::success) {
                result.reactive = certificate;
                result.status = AvoidanceIntentStatus::physicalRejected;
                return result;
            }
        }
        return publishRecovery(work.cache_, false);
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
    result.admission = AvoidanceAdmission::none;
    return result;
}
} // namespace beyond_the_stars::avoidance_detail
