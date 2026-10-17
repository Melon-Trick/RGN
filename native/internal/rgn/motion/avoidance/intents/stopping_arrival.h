#pragma once
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>

#include <optional>
#include <span>
namespace rgn::avoidance_detail {
/// Eager collective preparation only for active controllers sharing an explicit final goal.
/// Distinct goals keep ordinary reactive admission until the common recovery gate requests work.
/// Metadata discovery is bounded by maximumAgents.
[[nodiscard]] bool requiresStoppingArrival(std::span<const AvoidanceMotionIntent>);
/// Optional inward recovery for interacting explicit arrival/navigation-clearance envelopes.
/// A neighbour waits outside its own region. The original radii and ordered route prefixes
/// remain unchanged; distinct goals use the user's slowdown law near the owning endpoint,
/// while a shared goal preserves its existing clearance preference. Proposal checks
/// consume the common pair allowance; the owner certifies the complete stopped trajectory before
/// publication. No controller, observation or host body is modified or restarted from rest.
/// Facing-constrained profiles keep their ordinary supported controller/braking proposals.
[[nodiscard]] std::optional<Vec3> stoppingArrivalCommand(const IntentForecast&,
                                                         const MovementController&,
                                                         MotionIntentCache&,
                                                         std::span<const AvoidanceMotionIntent>,
                                                         const AvoidanceIntentSettings&,
                                                         AvoidanceIntentResult&);
} // namespace rgn::avoidance_detail
