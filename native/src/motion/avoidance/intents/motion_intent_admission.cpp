
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_step.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <utility>

namespace beyond_the_stars::avoidance_detail {
using namespace intent_admission_detail;

MotionIntentAdmission::MotionIntentAdmission() = default;
MotionIntentAdmission::~MotionIntentAdmission() = default;
AvoidanceIntentResult MotionIntentAdmission::step(IntentRuntime& runtime,
                                                  std::span<const AvoidanceMotionIntent> sources,
                                                  const AvoidanceIntentSettings& settings) {
    invalidatePending();
    return IntentStep(runtime, sources, settings, cache_, prepared_).run();
}
AvoidanceIntentResult IntentStep::run(IntentCapture* deferred, bool forWorker) {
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
        if (cache_ && reusable(*cache_, runtime, sources, settings))
            return reuseActive();
        const bool retryPaced = cache_ && paced(*cache_, runtime, sources, settings);
        if (!retryPaced)
            cache_.reset();
        reactive = runtime.prepareReactive();
        result.reactive = reactive;
        reactivePrepared = reactive.status == AvoidanceStepStatus::success;
        if (retryPaced && reactivePrepared)
            return reuseRefusal();
        cache_.reset();
        const auto recovery = needsRecovery();
        if (!recovery)
            return result;
        if (!*recovery)
            return publishOrdinary(preparedCurrent);
        if (deferred && !preparedCurrent)
            return captureRecovery(*deferred, forWorker);
        const bool reusedPreparation = preparedCurrent;
        auto scratch = prepareRecovery(reusedPreparation);
        if (!scratch)
            return result;
        return publishRecovery(std::move(scratch), reusedPreparation);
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
