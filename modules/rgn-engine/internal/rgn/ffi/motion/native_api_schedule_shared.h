#pragma once
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/native_api.h>

#include <optional>
namespace rgn::ffi_detail {
std::optional<NavigationMotionScheduleSettings>
motionScheduleSettings(const RgnMotionScheduleSettings*);
}
