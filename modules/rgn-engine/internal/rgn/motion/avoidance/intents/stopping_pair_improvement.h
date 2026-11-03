#pragma once

#include <rgn/motion/avoidance/intents/intent_forecast_replacement.h>

namespace rgn::avoidance_detail {
/// Pure merit check for profiles sampled from the same source on one uniform clock.
/// Both profiles must contain finite positions, share their initial position and
/// finish at exact linear rest. Extend the shorter terminal hold without storage.
/// At every common knot, candidate displacement projected onto baseline's frozen
/// preference must not decrease. Linear interpolation preserves that inequality
/// between knots. This does not certify physical feasibility or later replanning.
/// O(P+Q) time/O(1) auxiliary and retained storage for P/Q states; no allocation,
/// host callback or physical rollout. The caller owns all observation lifetimes.
[[nodiscard]] bool preservesForecastAdvance(const IntentForecast& candidate,
                                            const IntentForecast& baseline) noexcept;
/// Optional two-body improvement after ordinary stopping preparation completes.
/// Borrows one original ordinary conflict; copies only its two private controllers.
/// Tries the existing preferred-command/tangent catalog, sharing all work and
/// memory limits. A replacement must preserve each participant's projection on
/// its own preference over the complete stopping profiles and strictly improve
/// at least one first-step projection. This local merit is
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
