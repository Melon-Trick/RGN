#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/recovery_forecast.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/planning/core/query_interruption.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory_resource>

#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/control/reservation/recovery_validation.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn::motion_detail {
namespace {
template <bool Packed>
MotionForecast forecastRecovery(const NavigationReservationRecoveryAgent& agent,
                                NavigationReservationInfo stamp,
                                const NavigationReservationRecoverySettings& settings,
                                std::size_t remainingPoints,
                                const RecoveryForecast* forecast,
                                std::pmr::memory_resource* memory) {
    MotionForecast result(memory);
    auto& schedule = result.metadata;
    const auto interrupted = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (interrupted != PathStatus::success) {
        schedule.status = interrupted;
        return result;
    }
    if (remainingPoints < ((agent.controller || forecast) ? 3U : 2U)) {
        schedule.status = PathStatus::budgetExceeded;
        return result;
    }
    if (agent.controller || forecast) {
        const auto preview = NavigationMotionScheduleSettings{}
                                 .start(stamp.seconds)
                                 .step(settings.timeStep)
                                 .steps(std::min(settings.maximumSteps, remainingPoints - 2))
                                 .hold(settings.goalHoldSeconds)
                                 .brake(settings.braking)
                                 .offset(agent.execution.centerOffset);
        const auto rawPrediction = [&] {
            return forecast         ? forecast->predict(preview)
                   : agent.dynamics ? buildDrivenSchedule(*agent.controller,
                                                          *agent.dynamics->model,
                                                          agent.dynamics->settings,
                                                          agent.dynamics->observed,
                                                          preview,
                                                          settings.cbsSettings.execution)
                                          .schedule
                                    : buildMotionSchedule(*agent.controller,
                                                          agent.observed,
                                                          preview,
                                                          settings.cbsSettings.execution);
        };
        if constexpr (Packed) {
            if (!forecast && !agent.dynamics)
                result = buildMotionForecast(*agent.controller,
                                             agent.observed,
                                             preview,
                                             memory,
                                             settings.cbsSettings.execution);
            else
                schedule = rawPrediction();
        } else
            schedule = rawPrediction();
    } else {
        const auto position = agent.observation().position + agent.execution.centerOffset;
        const double end = stamp.seconds + settings.goalHoldSeconds;
        if (!agent.canHold() || !position.finite() || !std::isfinite(end) || end <= stamp.seconds)
            return result;
        schedule.status = PathStatus::success;
        schedule.terminal = agent.observation();
        schedule.points = {{position, stamp.seconds}, {position, end}};
    }
    const auto completed = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (completed != PathStatus::success) {
        schedule.status = completed;
        result.clear();
        return result;
    }
    if (schedule.status == PathStatus::success
        && (result.points().size() > remainingPoints || schedule.steps > settings.maximumSteps)) {
        schedule.status = PathStatus::budgetExceeded;
        result.clear();
    }
    return result;
}
} // namespace
NavigationMotionSchedule
forecastRecoveryMotion(const NavigationReservationRecoveryAgent& agent,
                       NavigationReservationInfo stamp,
                       const NavigationReservationRecoverySettings& settings,
                       std::size_t remainingPoints,
                       const RecoveryForecast* forecast) {
    return forecastRecovery<false>(
               agent, stamp, settings, remainingPoints, forecast, std::pmr::get_default_resource())
        .metadata;
}
MotionForecast forecastRecoveryStorage(const NavigationReservationRecoveryAgent& agent,
                                       NavigationReservationInfo stamp,
                                       const NavigationReservationRecoverySettings& settings,
                                       std::size_t remainingPoints,
                                       const RecoveryForecast* forecast,
                                       std::pmr::memory_resource* memory) {
    return forecastRecovery<true>(agent, stamp, settings, remainingPoints, forecast, memory);
}
} // namespace rgn::motion_detail
