#pragma once
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/native_api.h>

#include <optional>
namespace beyond_the_stars::ffi_detail {
std::optional<NavigationDrivenForecast> drivenForecast(const BtsDrivenInput*, bool needsController);
BtsDrivenState encodeDriven(const NavigationDrivenState&) noexcept;
BtsDrivenMovement encodeDriven(const NavigationDrivenMovement&) noexcept;
std::optional<NavigationMotionScheduleSettings>
drivenScheduleSettings(const BtsMotionScheduleSettings*);
BtsNavigationStatus copyDrivenSchedule(const NavigationDrivenSchedule&,
                                       BtsTimedPoint*,
                                       uint64_t,
                                       BtsDrivenScheduleInfo*);
} // namespace beyond_the_stars::ffi_detail
