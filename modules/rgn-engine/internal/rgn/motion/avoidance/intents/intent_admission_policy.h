#pragma once
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/navigation/foundation/navigation_types.h>
namespace rgn::avoidance_detail::intent_admission_detail {
/// Whether a finite reactive velocity supplies the complete requested change
/// along that change's axis. Orthogonal corrections remain unconstrained here;
/// zero requested change is satisfied. This is forecast eligibility, not a proof
/// of collision freedom, route feasibility or eventual arrival. Publication
/// still requires the shared physical/support/pair certificate.
/// For previous v, preferred p and selected s, require (p-v).(s-p) >= 0,
/// equivalently (p-v).(s-v) >= |p-v|^2 in real arithmetic. A merely positive
/// partial response can otherwise repeat until the progress watchdog refuses.
/// Widen before subtraction: differences of finite binary32 inputs and their
/// three products fit binary64 even when binary32 subtraction would overflow.
/// This remains a floating-point eligibility test, with no geometric epsilon.
/// O(1) time and auxiliary storage, no allocation, callback or retained state;
/// its existing source traversal is O(n), excluding observation/support
/// callbacks and separately budgeted forecasting. No CPU speedup is claimed.
inline bool preservesRequestedVelocityChange(const Vec3& previous,
                                             const Vec3& preferred,
                                             const Vec3& selected) noexcept {
    const auto component = [](float oldValue, float requested, float actual) noexcept {
        return (static_cast<double>(requested) - static_cast<double>(oldValue))
               * (static_cast<double>(actual) - static_cast<double>(requested));
    };
    return component(previous.x, preferred.x, selected.x)
               + component(previous.y, preferred.y, selected.y)
               + component(previous.z, preferred.z, selected.z)
           >= 0.;
}
/// A failed optional forecast can preserve a separately certified reactive step.
/// Stale, cancelled and invalid transactions never fall back to movement.
constexpr bool allowsReactiveFallback(AvoidanceIntentStatus status) noexcept {
    return status == AvoidanceIntentStatus::forecastRejected
           || status == AvoidanceIntentStatus::conflict
           || status == AvoidanceIntentStatus::budgetExhausted
           || status == AvoidanceIntentStatus::unsupportedCapability;
}
/// Shared source/cache validation and the only certified publication boundary.
/// Linear state excludes facing/up; callers requiring orientation compare those
/// separately. Configuration compares the immutable body/support/profile input.
bool sameLinearState(const MovementState&, const MovementState&) noexcept;
bool sameConfiguration(const IntentObservation&, const IntentObservation&) noexcept;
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
/// Validate the captured input read-set before its first publication. The certified
/// output command may differ from that input preference; it is not a source mutation.
/// Does not select commands, certify a physical step, allocate or publish anything.
bool unchangedPreparation(const MotionIntentCache&,
                          IntentRuntime&,
                          std::span<const AvoidanceMotionIntent>,
                          const AvoidanceIntentSettings&);
} // namespace rgn::avoidance_detail::intent_admission_detail
