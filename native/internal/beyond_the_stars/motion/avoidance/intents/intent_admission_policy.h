#pragma once
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
namespace beyond_the_stars::avoidance_detail::intent_admission_detail {
/// A failed optional forecast can preserve a separately certified reactive step.
/// Stale, cancelled and invalid transactions never fall back to movement.
constexpr bool allowsReactiveFallback(AvoidanceIntentStatus status) noexcept {
    return status == AvoidanceIntentStatus::forecastRejected
           || status == AvoidanceIntentStatus::conflict
           || status == AvoidanceIntentStatus::budgetExhausted
           || status == AvoidanceIntentStatus::unsupportedCapability;
}
/// Shared source/cache validation and the only certified publication boundary.
bool currentSupport(const IntentObservation&);
bool interruption(const QueryControl&, AvoidanceIntentResult&);
bool interruption(const AvoidanceIntentSettings&, AvoidanceIntentResult&);
bool validateSources(IntentRuntime&,
                     std::span<const AvoidanceMotionIntent>,
                     const AvoidanceIntentSettings&,
                     AvoidanceIntentResult&);
bool paced(const MotionIntentCache&,
           IntentRuntime&,
           std::span<const AvoidanceMotionIntent>,
           const AvoidanceIntentSettings&);
bool publishReactive(IntentRuntime&,
                     std::span<const AvoidanceMotionIntent>,
                     const AvoidanceIntentSettings&,
                     AvoidanceIntentResult&,
                     const QueryControl* additional = nullptr,
                     const bool* currentTransaction = nullptr);
bool matchingSources(const MotionIntentCache&, std::span<const AvoidanceMotionIntent>);
bool sameLimits(const MotionIntentCache&,
                const IntentRuntime&,
                std::size_t,
                const AvoidanceIntentSettings&);
void retainRefusal(MotionIntentCache&, const AvoidanceIntentResult&);
bool reusable(MotionIntentCache&,
              IntentRuntime&,
              std::span<const AvoidanceMotionIntent>,
              const AvoidanceIntentSettings&);
bool unchanged(IntentRuntime&, const MotionIntentCache&, bool comparePreferred = true);
} // namespace beyond_the_stars::avoidance_detail::intent_admission_detail
