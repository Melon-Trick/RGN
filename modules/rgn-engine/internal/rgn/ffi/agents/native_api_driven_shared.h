#pragma once
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/native_api.h>
#include <rgn/world/geometry/trajectory_constraint.h>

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
/// Only valid caller-owned receipt storage may be cleared. No input/callback is inspected.
[[nodiscard]] bool clearDrivenReceipt(RgnDrivenStepReceipt*) noexcept;
/// Pure fixed-size encoding of facts supplied by the native owner, never inferred from status/work.
[[nodiscard]] RgnDrivenStepReceipt
    encodeDrivenReceipt(std::optional<NavigationDrivenStepOrigin>,
                        std::optional<TrajectoryConstraintStamp> = std::nullopt) noexcept;
} // namespace rgn::ffi_detail
