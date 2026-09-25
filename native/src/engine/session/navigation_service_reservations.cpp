#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <span>
#include <vector>

namespace beyond_the_stars {
NavigationMotionSchedule
NavigationService::reservationTrajectory(NavigationAgentHandle handle,
                                         const MovementState& initial,
                                         const NavigationMotionScheduleSettings& settings) const {
    const auto* agent = implementation_ ? implementation_->resolve(handle) : nullptr;
    if (!agent || agent->observation.noLocomotion || agent->actionExecution || !agent->plan
        || (agent->state != NavigationServiceState::followingPath && !agent->reservationRecoverable)
        || agent->plan->segmentCount() != 1 || agent->plan->departure(0))
        return {};
    if (!implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)) {
        NavigationMotionSchedule result;
        result.status = PathStatus::staleVolume;
        return result;
    }
    return buildMotionSchedule(agent->controller, initial, settings);
}

NavigationDrivenSchedule NavigationService::drivenReservationTrajectory(
    NavigationAgentHandle handle,
    const NavigationDrivenForecast& observed,
    const NavigationMotionScheduleSettings& settings) const {
    const auto* agent = implementation_ ? implementation_->resolve(handle) : nullptr;
    if (!agent || !observed.valid() || agent->observation.noLocomotion || agent->actionExecution
        || !agent->plan || agent->plan->segmentCount() != 1 || agent->plan->departure(0)
        || (agent->state != NavigationServiceState::followingPath
            && !agent->reservationRecoverable))
        return {};
    if (!implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)) {
        NavigationDrivenSchedule result;
        result.schedule.status = PathStatus::staleVolume;
        return result;
    }
    return buildDrivenSchedule(
        agent->controller, *observed.model, observed.settings, observed.observed, settings);
}

NavigationReservationRecovery NavigationService::recoverReservations(
    NavigationReservations& table,
    std::span<const NavigationReservationObservation<NavigationAgentHandle>> observations,
    const NavigationReservationRecoverySettings& settings) {
    NavigationReservationRecovery result;
    if (!implementation_ || !settings.valid() || observations.empty())
        return result;
    if (observations.size() > settings.maximumAgents) {
        result.status = PathStatus::budgetExceeded;
        result.conflict.status = ReservationStatus::budgetExceeded;
        return result;
    }
    std::vector<NavigationReservationRecoveryAgent> group;
    group.reserve(observations.size());
    for (std::size_t i = 0; i < observations.size(); ++i) {
        result.failedAgent = i;
        const auto* agent = implementation_->resolve(observations[i].agent);
        if (!agent || !agent->reservationExecution || agent->observation.noLocomotion
            || agent->actionExecution)
            return result;
        const bool moving =
            agent->state == NavigationServiceState::followingPath || agent->reservationRecoverable;
        if (!moving && agent->state != NavigationServiceState::idle
            && agent->state != NavigationServiceState::succeeded
            && agent->state != NavigationServiceState::cancelled)
            return result;
        if (moving
            && (!agent->plan || agent->plan->segmentCount() != 1 || agent->plan->departure(0)))
            return result;
        if (moving && !implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return result;
        }
        group.push_back({moving ? &agent->controller : nullptr,
                         *agent->reservationExecution,
                         observations[i].state(),
                         observations[i].dynamics});
    }
    result = recoverMotionReservations(table, group, settings);
    if (result.status != PathStatus::success)
        return result;
    // Nothing below publication allocates. Recoverable controllers retained their cursor when
    // the rejected frame was rolled back; no route or physical observation is fabricated here.
    for (const auto& observation : observations) {
        auto* agent = implementation_->resolve(observation.agent);
        if (agent->reservationRecoverable) {
            agent->state = NavigationServiceState::followingPath;
            agent->pathStatus = agent->route.query.status;
        }
        agent->reservationRecoverable = false;
        agent->controller.braking(settings.braking);
        agent->reservationResult = result.conflict;
        agent->message.clear();
    }
    return result;
}

} // namespace beyond_the_stars
