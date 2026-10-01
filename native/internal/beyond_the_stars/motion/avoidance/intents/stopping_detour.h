#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <optional>

namespace beyond_the_stars {
class MovementController;
struct AvoidanceIntentSettings;
struct AvoidanceIntentResult;
namespace avoidance_detail {
struct IntentForecast;
struct MotionIntentCache;

/// Bounded holonomic tangent proposals after a route command conflicts with a body.
/// These are preferences only: the owner must certify the complete stopping rollout
/// against terrain and every participant before replacing its safe baseline.
inline constexpr std::size_t stoppingDetourProposalCount = 6;
[[nodiscard]] std::optional<Vec3> stoppingDetourCommand(IntentForecast& candidate,
                                                        const IntentForecast& actor,
                                                        const MovementController& source,
                                                        MotionIntentCache& cache,
                                                        std::size_t alternative,
                                                        const AvoidanceIntentSettings& settings,
                                                        AvoidanceIntentResult& result);
} // namespace avoidance_detail
} // namespace beyond_the_stars
