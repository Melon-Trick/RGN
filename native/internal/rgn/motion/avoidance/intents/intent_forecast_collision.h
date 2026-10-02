#pragma once

#include <rgn/motion/avoidance/intents/motion_intent_cache.h>

namespace rgn::avoidance_detail {
void sealIntentBounds(IntentForecast&);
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
