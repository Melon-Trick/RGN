#pragma once

#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/recovery_validation.h>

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
/// Catalogue owner variant; ordinary controller points are produced directly
/// into the caller's admitted PMR. Existing driven/action results stay raw.
/// Optional limit is borrowed for this call, initialized to none before any work
/// and kept none on exceptions. It describes only a normal native exhaustion;
/// it adds no bytes to retained forecasts and never classifies foreign counters.
[[nodiscard]] MotionForecast
forecastRecoveryStorage(const NavigationReservationRecoveryAgent& agent,
                        NavigationReservationInfo stamp,
                        const NavigationReservationRecoverySettings& settings,
                        std::size_t remainingPoints,
                        const RecoveryForecast* forecast,
                        std::pmr::memory_resource* memory,
                        MotionForecastLimit* limit = nullptr);
} // namespace rgn::motion_detail
