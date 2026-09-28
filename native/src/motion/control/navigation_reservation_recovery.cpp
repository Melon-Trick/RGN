#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {
bool NavigationReservationRecoverySettings::valid() const noexcept {
    return NavigationMotionScheduleSettings{}
               .step(timeStep)
               .steps(maximumSteps)
               .hold(goalHoldSeconds)
               .valid()
           && goalHoldSeconds > 0 && std::isfinite(trackingMargin) && trackingMargin >= 0
           && maximumAgents > 0 && maximumPoints >= 2 && maximumPriorityOrders > 0
           && (algorithm == NavigationReservationAlgorithm::priority
               || algorithm == NavigationReservationAlgorithm::cbs)
           && cbsSettings.valid();
}
NavigationReservationRecovery motion_detail::recoverMotionReservationsChecked(
    NavigationReservations& table,
    std::span<const NavigationReservationRecoveryAgent> agents,
    const NavigationReservationRecoverySettings& settings,
    const std::function<PathStatus()>& beforePublication,
    const std::function<PathStatus()>& admissionControl,
    std::span<const RecoveryForecast> forecasts) {
    NavigationReservationRecovery result;
    if (!forecasts.empty() && forecasts.size() != agents.size())
        return result;
    if (const auto invalid = motion_detail::invalidRecoveryGroup(agents.size(), settings))
        return *invalid;
    const auto stamp = table.info();
    std::vector<std::uint64_t> identities;
    identities.reserve(agents.size());
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const auto& agent = agents[i];
        result.failedAgent = i;
        if (!agent.execution.valid() || agent.execution.table.get() != &table
            || !agent.observation().valid() || (agent.dynamics && !agent.dynamics->valid())
            || !std::isfinite(agent.execution.radius + settings.trackingMargin)
            || (agent.controller && agent.execution.radius < agent.controller->agent().radius))
            return result;
        if (agent.execution.revision != stamp.revision) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return result;
        }
        identities.push_back(agent.execution.identity);
    }
    std::ranges::sort(identities);
    result.failedAgent = std::numeric_limits<std::size_t>::max();
    if (std::adjacent_find(identities.begin(), identities.end()) != identities.end())
        return result;
    result.schedules.reserve(agents.size());
    std::size_t pointCount{};
    for (std::size_t i = 0; i < agents.size(); ++i) {
        result.failedAgent = i;
        const auto& agent = agents[i];
        const auto* forecast = !forecasts.empty() && forecasts[i].predict ? &forecasts[i] : nullptr;
        NavigationMotionSchedule schedule;
        const auto remaining = settings.maximumPoints - pointCount;
        if (remaining < ((agent.controller || forecast) ? 3U : 2U)) {
            result.status = PathStatus::budgetExceeded;
            result.conflict.status = ReservationStatus::budgetExceeded;
            return result;
        }
        if (agent.controller || forecast) {
            const auto preview = NavigationMotionScheduleSettings{}
                                     .start(stamp.seconds)
                                     .step(settings.timeStep)
                                     .steps(std::min(settings.maximumSteps, remaining - 2))
                                     .hold(settings.goalHoldSeconds)
                                     .brake(settings.braking)
                                     .offset(agent.execution.centerOffset);
            schedule = forecast ? forecast->predict(preview)
                       : agent.dynamics
                           ? buildDrivenSchedule(*agent.controller,
                                                 *agent.dynamics->model,
                                                 agent.dynamics->settings,
                                                 agent.dynamics->observed,
                                                 preview)
                                 .schedule
                           : buildMotionSchedule(*agent.controller, agent.observed, preview);
        } else {
            const auto position = agent.observation().position + agent.execution.centerOffset;
            const double end = stamp.seconds + settings.goalHoldSeconds;
            if (!agent.canHold() || !position.finite() || !std::isfinite(end)
                || end <= stamp.seconds)
                return result;
            schedule.status = PathStatus::success;
            schedule.terminal = agent.observation();
            schedule.points = {{position, stamp.seconds}, {position, end}};
        }
        if (schedule.status != PathStatus::success) {
            result.status = schedule.status;
            result.conflict.status = schedule.status == PathStatus::budgetExceeded
                                         ? ReservationStatus::budgetExceeded
                                         : ReservationStatus::invalidRequest;
            return result;
        }
        if (schedule.points.size() > remaining || schedule.steps > settings.maximumSteps) {
            result.status = PathStatus::budgetExceeded;
            result.conflict.status = ReservationStatus::budgetExceeded;
            return result;
        }
        pointCount += schedule.points.size();
        result.schedules.push_back(std::move(schedule));
    }
    std::vector<NavigationPreparedReservation> prepared;
    prepared.reserve(agents.size());
    for (std::size_t i = 0; i < agents.size(); ++i)
        prepared.push_back(
            {agents[i].execution,
             agents[i].observation(),
             std::move(result.schedules[i]),
             agents[i].canHold()
                 && (forecasts.empty() || !forecasts[i].predict || forecasts[i].canWait)});
    return motion_detail::publishMotionReservationsChecked(
        table, std::move(prepared), settings, beforePublication, admissionControl);
}

NavigationReservationRecovery
recoverMotionReservations(NavigationReservations& table,
                          std::span<const NavigationReservationRecoveryAgent> agents,
                          const NavigationReservationRecoverySettings& settings) {
    return motion_detail::recoverMotionReservationsChecked(table, agents, settings, {}, {});
}
} // namespace beyond_the_stars
