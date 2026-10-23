#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/reservation/recovery_forecast.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>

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
// Dispatch the existing prediction contracts without claiming a point-limit
// certificate for a callback or driven model. Each source runs exactly once.
NavigationMotionSchedule rawRecoveryPrediction(const NavigationReservationRecoveryAgent& agent,
                                               const NavigationMotionScheduleSettings& preview,
                                               const RecoveryForecast* forecast,
                                               const QueryControl& control) {
    if (forecast)
        return forecast->predict(preview);
    if (agent.dynamics)
        return buildDrivenSchedule(*agent.controller,
                                   *agent.dynamics->model,
                                   agent.dynamics->settings,
                                   agent.dynamics->observed,
                                   preview,
                                   control)
            .schedule;
    return buildMotionSchedule(*agent.controller, agent.observed, preview, control);
}
template <bool Packed>
MotionForecast forecastRecovery(const NavigationReservationRecoveryAgent& agent,
                                NavigationReservationInfo stamp,
                                const NavigationReservationRecoverySettings& settings,
                                std::size_t remainingPoints,
                                const RecoveryForecast* forecast,
                                std::pmr::memory_resource* memory,
                                MotionForecastLimit& limit) {
    MotionForecast result(memory);
    auto& schedule = result.metadata;
    const auto interrupted = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (interrupted != PathStatus::success) {
        schedule.status = interrupted;
        return result;
    }
    if (remainingPoints < ((agent.controller || forecast) ? 3U : 2U)) {
        schedule.status = PathStatus::budgetExceeded;
        limit = MotionForecastLimit::points;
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
        if constexpr (Packed) {
            if (!forecast && !agent.dynamics)
                result = buildMotionForecast(*agent.controller,
                                             agent.observed,
                                             preview,
                                             memory,
                                             settings.cbsSettings.execution,
                                             &limit);
            else
                schedule =
                    rawRecoveryPrediction(agent, preview, forecast, settings.cbsSettings.execution);
        } else
            schedule =
                rawRecoveryPrediction(agent, preview, forecast, settings.cbsSettings.execution);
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
        limit = MotionForecastLimit::none;
        result.clear();
        return result;
    }
    if (schedule.status == PathStatus::success
        && (result.points().size() > remainingPoints || schedule.steps > settings.maximumSteps)) {
        schedule.status = PathStatus::budgetExceeded;
        result.clear();
    }
    if (limit == MotionForecastLimit::steps && remainingPoints > 2
        && remainingPoints - 2 < settings.maximumSteps)
        limit = MotionForecastLimit::points;
    return result;
}
} // namespace
NavigationMotionSchedule
forecastRecoveryMotion(const NavigationReservationRecoveryAgent& agent,
                       NavigationReservationInfo stamp,
                       const NavigationReservationRecoverySettings& settings,
                       std::size_t remainingPoints,
                       const RecoveryForecast* forecast) {
    MotionForecastLimit limit{MotionForecastLimit::none};
    return forecastRecovery<false>(agent,
                                   stamp,
                                   settings,
                                   remainingPoints,
                                   forecast,
                                   std::pmr::get_default_resource(),
                                   limit)
        .metadata;
}
MotionForecast forecastRecoveryStorage(const NavigationReservationRecoveryAgent& agent,
                                       NavigationReservationInfo stamp,
                                       const NavigationReservationRecoverySettings& settings,
                                       std::size_t remainingPoints,
                                       const RecoveryForecast* forecast,
                                       std::pmr::memory_resource* memory,
                                       MotionForecastLimit* limit) {
    if (limit)
        *limit = MotionForecastLimit::none;
    MotionForecastLimit observedLimit{MotionForecastLimit::none};
    auto result = forecastRecovery<true>(
        agent, stamp, settings, remainingPoints, forecast, memory, observedLimit);
    if (limit)
        *limit = observedLimit;
    return result;
}
} // namespace rgn::motion_detail
