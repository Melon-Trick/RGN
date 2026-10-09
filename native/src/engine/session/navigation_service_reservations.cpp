#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/recovery_validation.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <span>
#include <utility>
#include <vector>

namespace rgn {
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
    const NavigationMotionScheduleSettings& settings,
    std::vector<TrajectoryConstraintStamp>* stamps) const {
    return drivenReservationTrajectory(handle, observed, settings, stamps, {});
}
NavigationDrivenSchedule
NavigationService::drivenReservationTrajectory(NavigationAgentHandle handle,
                                               const NavigationDrivenForecast& observed,
                                               const NavigationMotionScheduleSettings& settings,
                                               std::vector<TrajectoryConstraintStamp>* stamps,
                                               const QueryControl& execution) const {
    if (stamps)
        stamps->clear();
    const auto* agent = implementation_ ? implementation_->resolve(handle) : nullptr;
    if (!agent || !observed.valid() || agent->observation.noLocomotion || !agent->plan
        || (agent->state != NavigationServiceState::followingPath
            && agent->state != NavigationServiceState::executingTransition
            && !agent->reservationRecoverable))
        return {};
    if (!implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)) {
        NavigationDrivenSchedule result;
        result.schedule.status = PathStatus::staleVolume;
        return result;
    }
    if (agent->actionExecution || agent->plan->segmentCount() != 1 || agent->plan->departure(0))
        return Implementation::forecastDrivenPlayback(
            *this, handle, observed, settings, stamps, execution);
    auto result = buildDrivenSchedule(agent->controller,
                                      *observed.model,
                                      observed.settings,
                                      observed.observed,
                                      settings,
                                      execution);
    if (stamps && result.schedule.status == PathStatus::success) {
        const auto stamp = agent->controller.motionPlan()->constraintStamp();
        if (!stamp)
            return {};
        stamps->assign(result.schedule.points.size() - 1, *stamp);
    }
    return result;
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
    std::vector<motion_detail::RecoveryForecast> forecasts(observations.size());
    std::vector<std::pair<NavigationMoveRequestId, bool>> requests;
    requests.reserve(observations.size());
    for (std::size_t i = 0; i < observations.size(); ++i) {
        result.failedAgent = i;
        const auto* agent = implementation_->resolve(observations[i].agent);
        if (!agent || !agent->reservationExecution || agent->observation.noLocomotion
            || (observations[i].dynamics && observations[i].actionPrediction))
            return result;
        const bool moving = agent->state == NavigationServiceState::followingPath
                            || agent->state == NavigationServiceState::executingTransition
                            || agent->reservationRecoverable;
        if (!moving && agent->state != NavigationServiceState::idle
            && agent->state != NavigationServiceState::succeeded
            && agent->state != NavigationServiceState::cancelled
            && agent->state != NavigationServiceState::failed)
            return result;
        if (moving && !agent->plan)
            return result;
        const bool composite = moving
                               && (agent->actionExecution || agent->plan->segmentCount() != 1
                                   || agent->plan->departure(0));
        if (composite) {
            if (agent->reservationRecoverable && agent->actionExecution)
                return result;
            const auto handle = observations[i].agent;
            const auto observed = observations[i].observed;
            const auto predict = observations[i].actionPrediction;
            const auto dynamics = observations[i].dynamics;
            forecasts[i] = {
                [this,
                 handle,
                 observed,
                 predict,
                 dynamics,
                 execution = settings.cbsSettings.execution](
                    const NavigationMotionScheduleSettings& preview) {
                    return dynamics
                               ? Implementation::forecastDrivenPlayback(
                                     *this, handle, *dynamics, preview, nullptr, execution)
                                     .schedule
                               : Implementation::forecastPlayback(
                                     *this, handle, observed, preview, predict, nullptr, execution);
                },
                !agent->actionExecution};
        }
        requests.emplace_back(agent->request, moving);
        if (moving && !implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return result;
        }
        group.push_back({moving && !composite ? &agent->controller : nullptr,
                         *agent->reservationExecution,
                         observations[i].state(),
                         observations[i].dynamics});
    }
    const auto validate = [&] {
        for (std::size_t i = 0; i < observations.size(); ++i) {
            const auto* agent = implementation_->resolve(observations[i].agent);
            if (!agent || agent->request != requests[i].first
                || (requests[i].second
                    && !implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)))
                return PathStatus::staleVolume;
        }
        return PathStatus::success;
    };
    result = motion_detail::recoverMotionReservationsChecked(
        table, group, settings, validate, {}, forecasts);
    if (result.status != PathStatus::success)
        return result;
    // Nothing below publication allocates. Recoverable controllers retained their cursor when
    // the rejected frame was rolled back; no route or physical observation is fabricated here.
    for (const auto& observation : observations) {
        auto* agent = implementation_->resolve(observation.agent);
        if (!agent) {
            result.status = PathStatus::staleVolume;
            result.conflict.status = ReservationStatus::stale;
            return result;
        }
        if (agent->reservationRecoverable) {
            agent->state = NavigationServiceState::followingPath;
            agent->pathStatus = agent->route.query.status;
        }
        agent->reservationRecoverable = false;
        agent->controller.braking(settings.braking);
        agent->reservationResult = result.conflict;
        // A newly admitted stationary hold does not erase the cause of a terminal request.
        if (agent->state != NavigationServiceState::failed
            && agent->state != NavigationServiceState::cancelled)
            agent->message.clear();
    }
    return result;
}

} // namespace rgn
