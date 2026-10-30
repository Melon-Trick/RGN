#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <optional>

namespace rgn {
class MovementController;
struct AvoidanceIntentSettings;
struct AvoidanceIntentResult;
namespace avoidance_detail {
struct IntentForecast;
struct MotionIntentCache;

/// A first command is not a certificate. refinable means a direction was built
/// at exact rest: a smaller representable preference may still pass reentry even
/// if this full-size command did not. Missing direction/capability and displacement
/// lost to representation do not justify another level. Error/work status remains
/// in the enclosing result; callers must preserve interruptions and quotas.
struct StoppingDetourProposal {
    std::optional<Vec3> velocity;
    bool refinable{};
};

/// Bounded holonomic tangent proposals after a route command conflicts with a body.
/// These are preferences only: the owner must certify the complete stopping rollout
/// against terrain and every participant before replacing its safe baseline.
/// velocityScale is a numerical search coordinate in (0,1], not a speed limit.
/// Scales below one require observed exact rest, preserve all public body/dynamics
/// limits, and refuse a displacement lost to float representation. The owner admits
/// this refinement only after the complete historical catalog leaves a group hold.
inline constexpr std::size_t stoppingDetourProposalCount = 6;
[[nodiscard]] StoppingDetourProposal stoppingDetourCommand(IntentForecast& candidate,
                                                           const IntentForecast& actor,
                                                           const MovementController& source,
                                                           MotionIntentCache& cache,
                                                           std::size_t alternative,
                                                           const AvoidanceIntentSettings& settings,
                                                           AvoidanceIntentResult& result,
                                                           float velocityScale = 1.F);
} // namespace avoidance_detail
} // namespace rgn
