#pragma once

#include <rgn/motion/actions/navigation_action_trajectory.h>
#include <rgn/motion/control/navigation_motion_schedule.h>

namespace rgn {
/// Preview a retained continuous action from its current local time, without starting or
/// acknowledging an action. Each tick uses min(elapsed + dt, duration), exactly as playback.
/// Points describe the linear displacement between those samples, not an unsampled continuous
/// collision certificate. The host must use the same tick and check its swept body.
/// No landing impulse is invented: a nonzero terminal velocity/acceleration forbids goal dwell.
/// A zero dwell allows concatenation with an explicitly modelled landing/next route segment.
[[nodiscard]] NavigationMotionSchedule
buildActionSchedule(const NavigationActionTrajectory& trajectory,
                    float elapsedSeconds,
                    const NavigationMotionScheduleSettings& settings);
} // namespace rgn
