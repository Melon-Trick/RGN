#pragma once

#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>

namespace rgn::avoidance_detail {
/// Optional two-body improvement after ordinary stopping preparation completes.
/// Borrows one original ordinary conflict; copies only its two private controllers.
/// Tries the existing preferred-command/tangent catalog, sharing all work and
/// memory limits. A replacement must preserve each participant's projection on
/// its own preference and strictly improve at least one. This local merit is
/// not an arrival or global optimality guarantee. Full physical rollouts and the
/// shared group transaction remain authoritative for feasibility/publication.
/// True preserves a complete group, including on optional quota/capacity refusal;
/// false propagates interruption or invalid transaction input. Counters retain
/// actual attempted work. The enclosing strategy finalizes the success status.
[[nodiscard]] bool improveStoppingPair(MotionIntentCache&,
                                       IntentForecastPair,
                                       const AvoidanceIntentSettings&,
                                       AvoidanceIntentResult&);
} // namespace rgn::avoidance_detail
