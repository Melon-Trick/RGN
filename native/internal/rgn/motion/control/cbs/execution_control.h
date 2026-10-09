#pragma once
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
namespace rgn::motion_detail {
inline void checkCbsExecution(const QueryControl& control,
                              const NavigationReservationCbsSettings& settings) {
    const auto configured = query_detail::interruptionStatus(settings.execution);
    if (configured != PathStatus::success)
        throw query_detail::QueryFailure(configured);
    const auto status = query_detail::interruptionStatus(control);
    if (status != PathStatus::success)
        throw query_detail::QueryFailure(status);
}
} // namespace rgn::motion_detail
