#pragma once
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/native_api.h>

#include <cstdint>
#include <optional>
namespace rgn::ffi_detail {
NavigationReservationExecution reservationExecution(const RgnReservations&,
                                                    const RgnDrivenReservationBody&);
std::optional<NavigationDrivenForecast> drivenForecast(const RgnDrivenInput*, bool needsController);
RgnDrivenState encodeDriven(const NavigationDrivenState&) noexcept;
RgnDrivenMovement encodeDriven(const NavigationDrivenMovement&) noexcept;
RgnNavigationStatus copyDrivenSchedule(const NavigationDrivenSchedule&,
                                       RgnTimedPoint*,
                                       uint64_t,
                                       RgnDrivenScheduleInfo*);
} // namespace rgn::ffi_detail
