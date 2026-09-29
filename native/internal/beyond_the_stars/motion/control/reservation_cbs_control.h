#pragma once
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>
namespace beyond_the_stars::motion_detail {
inline void checkCbsExecution(const QueryControl& control,
                              const NavigationReservationCbsSettings& settings) {
    const auto configured = query_detail::interruptionStatus(settings.execution);
    if (configured != PathStatus::success)
        throw query_detail::QueryFailure(configured);
    const auto status = query_detail::interruptionStatus(control);
    if (status != PathStatus::success)
        throw query_detail::QueryFailure(status);
}
} // namespace beyond_the_stars::motion_detail
