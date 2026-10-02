#pragma once

#include <rgn/motion/control/reservation_recovery_validation.h>

#include <cstddef>

namespace rgn::motion_detail {
/// One physical forecast used by recovery and route-catalog preparation. No table mutation,
/// controller installation or route choice occurs here; callers retain the observed provenance.
[[nodiscard]] NavigationMotionSchedule
forecastRecoveryMotion(const NavigationReservationRecoveryAgent& agent,
                       NavigationReservationInfo stamp,
                       const NavigationReservationRecoverySettings& settings,
                       std::size_t remainingPoints,
                       const RecoveryForecast* forecast);
} // namespace rgn::motion_detail
