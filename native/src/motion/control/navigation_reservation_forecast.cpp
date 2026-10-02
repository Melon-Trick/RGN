#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation_recovery_forecast.h>
#include <rgn/planning/core/query_interruption.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/control/reservation_recovery_validation.h"
#include "rgn/planning/coordination/navigation_reservations.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn::motion_detail {
NavigationMotionSchedule
forecastRecoveryMotion(const NavigationReservationRecoveryAgent& agent,
                       NavigationReservationInfo stamp,
                       const NavigationReservationRecoverySettings& settings,
                       std::size_t remainingPoints,
                       const RecoveryForecast* forecast) {
    NavigationMotionSchedule schedule;
    const auto interrupted = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (interrupted != PathStatus::success) {
        schedule.status = interrupted;
        return schedule;
    }
    if (remainingPoints < ((agent.controller || forecast) ? 3U : 2U)) {
        schedule.status = PathStatus::budgetExceeded;
        return schedule;
    }
    if (agent.controller || forecast) {
        const auto preview = NavigationMotionScheduleSettings{}
                                 .start(stamp.seconds)
                                 .step(settings.timeStep)
                                 .steps(std::min(settings.maximumSteps, remainingPoints - 2))
                                 .hold(settings.goalHoldSeconds)
                                 .brake(settings.braking)
                                 .offset(agent.execution.centerOffset);
        schedule =
            forecast ? forecast->predict(preview)
            : agent.dynamics
                ? buildDrivenSchedule(*agent.controller,
                                      *agent.dynamics->model,
                                      agent.dynamics->settings,
                                      agent.dynamics->observed,
                                      preview,
                                      settings.cbsSettings.execution)
                      .schedule
                : buildMotionSchedule(
                      *agent.controller, agent.observed, preview, settings.cbsSettings.execution);
    } else {
        const auto position = agent.observation().position + agent.execution.centerOffset;
        const double end = stamp.seconds + settings.goalHoldSeconds;
        if (!agent.canHold() || !position.finite() || !std::isfinite(end) || end <= stamp.seconds)
            return schedule;
        schedule.status = PathStatus::success;
        schedule.terminal = agent.observation();
        schedule.points = {{position, stamp.seconds}, {position, end}};
    }
    const auto completed = query_detail::interruptionStatus(settings.cbsSettings.execution);
    if (completed != PathStatus::success) {
        schedule.status = completed;
        schedule.points.clear();
        return schedule;
    }
    if (schedule.status == PathStatus::success
        && (schedule.points.size() > remainingPoints || schedule.steps > settings.maximumSteps)) {
        schedule.status = PathStatus::budgetExceeded;
        schedule.points.clear();
    }
    return schedule;
}
} // namespace rgn::motion_detail
