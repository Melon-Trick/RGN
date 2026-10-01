#pragma once
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>

#include <optional>
#include <span>
namespace beyond_the_stars::avoidance_detail {
/// Opt-in stopping policy for active controllers sharing an explicit final region.
/// Metadata discovery is bounded by maximumAgents; proposal checks consume the
/// common pair allowance. No controller, observation or host body is modified.
[[nodiscard]] bool requiresStoppingArrival(std::span<const AvoidanceMotionIntent>);
[[nodiscard]] std::optional<Vec3> stoppingArrivalCommand(const IntentForecast&,
                                                         const MovementController&,
                                                         MotionIntentCache&,
                                                         std::span<const AvoidanceMotionIntent>,
                                                         const AvoidanceIntentSettings&,
                                                         AvoidanceIntentResult&);
} // namespace beyond_the_stars::avoidance_detail
