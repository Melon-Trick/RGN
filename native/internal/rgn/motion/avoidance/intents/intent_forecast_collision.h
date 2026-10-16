#pragma once

#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <optional>

namespace rgn::avoidance_detail {
void sealIntentBounds(IntentForecast&);
/// Synchronous borrow of one completed linear forecast interval and its immutable
/// body envelopes. Projection removes one coordinate without float arithmetic.
struct IntentPairChord {
    const NavigationTimedPoint& from;
    const NavigationTimedPoint& to;
    const IntentObservation& body;
};
/// Positive means a shared projected-disc occupancy test proves separation.
/// False supplies no certificate; sphere evidence remains authoritative. nullopt
/// preserves interruption/budget refusal in result. Every extra oracle call is
/// charged to the existing pair budget. No allocation, retained input or callback.
[[nodiscard]] std::optional<bool> certifyProjectedIntentSeparation(
    IntentPairChord first, IntentPairChord second, double roundingReserve,
    const AvoidanceIntentSettings& settings, AvoidanceIntentResult& result);
/// Certify two completed forecasts with the shared continuous occupancy oracle.
/// Terminal states must be at rest. Their final positions remain occupied after
/// their individual horizons, without allocating or extending the retained paths.
/// Work and interruption share the enclosing forecast's counters and policy.
[[nodiscard]] bool certifyIntentPair(const IntentForecast& a,
                                     const IntentForecast& b,
                                     float timeStep,
                                     const AvoidanceIntentSettings& settings,
                                     AvoidanceIntentResult& result);
} // namespace rgn::avoidance_detail
