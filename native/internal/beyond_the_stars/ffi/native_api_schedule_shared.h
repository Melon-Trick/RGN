#pragma once
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/native_api.h>

#include <optional>
namespace beyond_the_stars::ffi_detail {
std::optional<NavigationMotionScheduleSettings>
motionScheduleSettings(const BtsMotionScheduleSettings*);
}
