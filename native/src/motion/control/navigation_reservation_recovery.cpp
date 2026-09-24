#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_batch_scheduler.h>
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
           && std::isfinite(trackingMargin) && trackingMargin >= 0 && maximumAgents > 0
           && maximumPoints >= 2 && maximumPriorityOrders > 0;
}
NavigationReservationRecovery motion_detail::recoverMotionReservationsChecked(
    NavigationReservations& table,
    std::span<const NavigationReservationRecoveryAgent> agents,
    const NavigationReservationRecoverySettings& settings,
    const std::function<PathStatus()>& beforePublication,
    const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    if (!settings.valid() || agents.empty())
        return result;
    if (agents.size() > settings.maximumAgents || agents.size() > settings.maximumPoints / 2) {
        result.status = PathStatus::budgetExceeded;
        result.conflict.status = ReservationStatus::budgetExceeded;
        return result;
    }
    const auto stamp = table.info();
    std::vector<std::uint64_t> identities;
    identities.reserve(agents.size());
    for (std::size_t i = 0; i < agents.size(); ++i) {
        const auto& agent = agents[i];
        result.failedAgent = i;
        if (!agent.execution.valid() || agent.execution.table.get() != &table
            || !agent.observed.valid()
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
        NavigationMotionSchedule schedule;
        const auto remaining = settings.maximumPoints - pointCount;
        if (remaining < (agent.controller ? 3U : 2U)) {
            result.status = PathStatus::budgetExceeded;
            result.conflict.status = ReservationStatus::budgetExceeded;
            return result;
        }
        if (agent.controller) {
            const auto preview = NavigationMotionScheduleSettings{}
                                     .start(stamp.seconds)
                                     .step(settings.timeStep)
                                     .steps(std::min(settings.maximumSteps, remaining - 2))
                                     .hold(settings.goalHoldSeconds)
                                     .brake(settings.braking)
                                     .offset(agent.execution.centerOffset);
            schedule = buildMotionSchedule(*agent.controller, agent.observed, preview);
        } else {
            const auto position = agent.observed.position + agent.execution.centerOffset;
            const double end = stamp.seconds + settings.goalHoldSeconds;
            if (agent.observed.velocity != Vec3{} || agent.observed.acceleration != Vec3{}
                || !position.finite() || !std::isfinite(end) || end <= stamp.seconds)
                return result;
            schedule.status = PathStatus::success;
            schedule.terminal = agent.observed;
            schedule.points = {{position, stamp.seconds}, {position, end}};
        }
        if (schedule.status != PathStatus::success) {
            result.status = schedule.status;
            result.conflict.status = schedule.status == PathStatus::budgetExceeded
                                         ? ReservationStatus::budgetExceeded
                                         : ReservationStatus::invalidRequest;
            return result;
        }
        pointCount += schedule.points.size();
        result.schedules.push_back(std::move(schedule));
    }
    std::vector<NavigationReservationRequest> requests;
    requests.reserve(agents.size());
    for (std::size_t i = 0; i < agents.size(); ++i)
        requests.push_back({agents[i].execution.identity,
                            agents[i].execution.radius + settings.trackingMargin,
                            result.schedules[i].points});
    result.failedAgent = std::numeric_limits<std::size_t>::max();
    if (beforePublication) {
        const auto status = beforePublication();
        if (status != PathStatus::success) {
            result.status = status;
            result.conflict.status = status == PathStatus::staleVolume
                                         ? ReservationStatus::stale
                                         : ReservationStatus::invalidRequest;
            return result;
        }
    }
    const bool resting = std::ranges::all_of(agents, [](const auto& agent) {
        return agent.observed.velocity == Vec3{} && agent.observed.acceleration == Vec3{};
    });
    if (settings.delayDeparture && !settings.braking && resting) {
        std::vector<coordination_detail::MutableReservationRequest> scheduled;
        scheduled.reserve(agents.size());
        for (std::size_t i = 0; i < agents.size(); ++i)
            scheduled.push_back(
                {requests[i].agent, requests[i].radius, &result.schedules[i].points});
        auto admissionStatus = PathStatus::success;
        const auto continueSearch = [&]() {
            admissionStatus = admissionControl ? admissionControl() : PathStatus::success;
            return admissionStatus == PathStatus::success;
        };
        result.conflict = coordination_detail::ReservationBatchScheduler::schedule(
            table,
            stamp.revision,
            scheduled,
            static_cast<double>(settings.timeStep),
            settings.maximumPoints,
            settings.maximumPriorityOrders,
            continueSearch);
        if (admissionStatus != PathStatus::success) {
            result.status = admissionStatus;
            return result;
        }
    } else {
        result.conflict = table.reserveAll(stamp.revision, requests);
    }
    switch (result.conflict.status) {
        case ReservationStatus::success:
            result.status = PathStatus::success;
            break;
        case ReservationStatus::conflict:
            result.status = PathStatus::noPath;
            break;
        case ReservationStatus::stale:
            result.status = PathStatus::staleVolume;
            break;
        case ReservationStatus::budgetExceeded:
            result.status = PathStatus::budgetExceeded;
            break;
        case ReservationStatus::invalidRequest:
            result.status = PathStatus::invalidRequest;
            break;
    }
    return result;
}
NavigationReservationRecovery
recoverMotionReservations(NavigationReservations& table,
                          std::span<const NavigationReservationRecoveryAgent> agents,
                          const NavigationReservationRecoverySettings& settings) {
    return motion_detail::recoverMotionReservationsChecked(table, agents, settings, {}, {});
}
} // namespace beyond_the_stars
