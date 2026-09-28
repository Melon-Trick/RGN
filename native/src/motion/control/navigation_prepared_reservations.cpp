#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_batch_scheduler.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>
namespace beyond_the_stars {
std::optional<NavigationReservationRecovery>
motion_detail::invalidPreparedReservations(const NavigationReservations& table,
                                           std::span<const NavigationPreparedReservation> agents,
                                           const NavigationReservationRecoverySettings& settings,
                                           NavigationReservationInfo stamp,
                                           std::pmr::memory_resource* memory) {
    NavigationReservationRecovery result;
    if (const auto invalid = motion_detail::invalidRecoveryGroup(agents.size(), settings))
        return *invalid;
    std::size_t pointCount{};
    std::pmr::vector<std::uint64_t> identities(memory);
    identities.reserve(agents.size());
    for (std::size_t i = 0; i < agents.size(); ++i) {
        result.failedAgent = i;
        const auto& agent = agents[i];
        const auto& schedule = agent.schedule;
        if (!agent.execution.valid() || agent.execution.table.get() != &table
            || !agent.observed.valid()
            || !std::isfinite(agent.execution.radius + settings.trackingMargin))
            return result;
        if (agent.execution.revision != stamp.revision) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return result;
        }
        if (schedule.points.size() > settings.maximumPoints - pointCount
            || schedule.steps > settings.maximumSteps) {
            result.status = PathStatus::budgetExceeded;
            result.conflict.status = ReservationStatus::budgetExceeded;
            return result;
        }
        if (schedule.status != PathStatus::success || schedule.points.size() < 2
            || !schedule.terminal.valid() || schedule.terminal.velocity != Vec3{}
            || schedule.terminal.acceleration != Vec3{}
            || schedule.points.front().seconds != stamp.seconds
            || schedule.points.front().position
                   != agent.observed.position + agent.execution.centerOffset
            || schedule.points.back().position
                   != schedule.terminal.position + agent.execution.centerOffset)
            return result;
        const auto& last = schedule.points.back();
        const auto& rest = schedule.points[schedule.points.size() - 2];
        if (last.position != rest.position
            || last.seconds < rest.seconds + settings.goalHoldSeconds)
            return result;
        pointCount += schedule.points.size();
        identities.push_back(agent.execution.identity);
    }
    std::ranges::sort(identities);
    result.failedAgent = std::numeric_limits<std::size_t>::max();
    if (std::adjacent_find(identities.begin(), identities.end()) != identities.end())
        return result;
    return std::nullopt;
}
NavigationReservationRecovery motion_detail::publishPriorityMotionReservationsChecked(
    NavigationReservations& table,
    std::vector<NavigationPreparedReservation> agents,
    const NavigationReservationRecoverySettings& settings,
    const std::function<PathStatus()>& beforePublication,
    const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    const auto stamp = table.info();
    if (const auto invalid =
            motion_detail::invalidPreparedReservations(table, agents, settings, stamp))
        return *invalid;
    result.schedules.reserve(agents.size());
    for (auto& agent : agents)
        result.schedules.push_back(std::move(agent.schedule));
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
        return agent.canWait && agent.observed.velocity == Vec3{}
               && agent.observed.acceleration == Vec3{};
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
    result.status = motion_detail::reservationPathStatus(result.conflict.status);
    return result;
}
NavigationReservationRecovery
publishMotionReservations(NavigationReservations& table,
                          std::vector<NavigationPreparedReservation> agents,
                          const NavigationReservationRecoverySettings& settings) {
    return motion_detail::publishMotionReservationsChecked(
        table, std::move(agents), settings, {}, {});
}
} // namespace beyond_the_stars
