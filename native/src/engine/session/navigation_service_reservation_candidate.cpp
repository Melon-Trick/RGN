#include <beyond_the_stars/engine/session/reservation_replacement.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <algorithm>
#include <chrono>
#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/engine/session/service_planning.h"
#include "beyond_the_stars/motion/actions/navigation_action_system.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_motion_schedule.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars::engine_detail {
PathStatus ServicePlanning::prepareReservationReplacement(
    NavigationService& service,
    const ReservationReplan& request,
    const NavigationReservationRecoverySettings& settings,
    NavigationMoveRequestId requestId,
    ReservationReplacement& replacement) {
    auto* implementation = service.implementation_.get();
    auto* agent = implementation ? implementation->resolve(request.observation.agent) : nullptr;
    if (!agent || !agent->reservationExecution || agent->observation.noLocomotion
        || agent->actionExecution || agent->planningCancellation || !request.settings.valid()
        || (request.observation.dynamics && request.observation.actionPrediction)
        || !request.observation.valid() || (request.destination && !request.destination->finite())
        || (request.newRequest && (!request.destination || !requestId)))
        return PathStatus::invalidRequest;
    if (agent->reservationExecution->radius < agent->profile.radius)
        return PathStatus::invalidRequest;
    replacement.agent = agent;
    replacement.newRequest = request.newRequest;
    if (!request.destination)
        return PathStatus::success;
    auto controlled = request.settings;
    auto& execution = controlled.pathfinding.execution;
    const auto& groupControl = settings.cbsSettings.execution;
    execution.deadline = std::min(execution.deadline, groupControl.deadline);
    execution.addRuntimeCancellationFlag(groupControl.cancellationFlag);
    for (const auto& flag : groupControl.runtimeCancellationFlags)
        execution.addRuntimeCancellationFlag(flag);
    if (!execution.memoryBudget)
        execution.memoryBudget = settings.cbsSettings.sharedMemory();
    const auto interrupted = query_detail::interruptionStatus(execution);
    if (interrupted != PathStatus::success)
        return interrupted;
    auto& work = replacement.work;
    work = prepareGoal(service,
                       request.observation.agent,
                       request.observation.state().position,
                       *request.destination,
                       controlled);
    work.request = request.newRequest ? requestId : agent->request;
    if (work.route.query.status != PathStatus::success)
        return work.route.query.status;
    if (work.query.pathfinding.execution.cancellationRequested())
        return PathStatus::cancelled;
    if (std::chrono::steady_clock::now() >= work.query.pathfinding.execution.deadline)
        return PathStatus::timedOut;
    if (!implementation->routeCurrent(work.route))
        return PathStatus::staleVolume;
    if (work.plan && work.plan->status() == MotionPlanStatus::budgetExceeded)
        return PathStatus::budgetExceeded;
    if (!work.plan)
        return PathStatus::invalidRequest;
    if (work.plan->segmentCount() != 1 || work.plan->departure(0)) {
        if (settings.braking)
            return PathStatus::invalidRequest;
        replacement.playback = implementation->snapshotPlayback(
            request.observation.agent, &work.route, &*work.plan, work.request);
        if (!replacement.playback)
            return PathStatus::invalidRequest;
        replacement.controller = snapshotMotionController(
            replacement.playback->implementation_->resolve(request.observation.agent)->controller);
        return replacement.controller ? PathStatus::success : PathStatus::invalidRequest;
    }
    replacement.controller.emplace(agent->profile, agent->controllerSettings);
    return replacement.controller->setMotionPlan(*work.plan) ? PathStatus::success
                                                             : PathStatus::invalidRequest;
}

motion_detail::RecoveryForecast
ServicePlanning::forecastReservationReplacement(ReservationReplacement& replacement,
                                                const ReservationReplan& request) {
    if (!replacement.playback)
        return {};
    return {
        [&replacement,
         handle = request.observation.agent,
         observed = request.observation.observed,
         predict = request.observation.actionPrediction,
         execution = replacement.work.query.pathfinding.execution,
         dynamics =
             request.observation.dynamics](const NavigationMotionScheduleSettings& settings) {
            return dynamics
                       ? NavigationService::Implementation::forecastDrivenPlayback(
                             *replacement.playback, handle, *dynamics, settings, nullptr, execution)
                             .schedule
                       : NavigationService::Implementation::forecastPlayback(*replacement.playback,
                                                                             handle,
                                                                             observed,
                                                                             settings,
                                                                             predict,
                                                                             nullptr,
                                                                             execution);
        },
        true};
}

void ServicePlanning::installReservationReplacement(
    ReservationReplacement& replacement,
    const NavigationReservationRecoverySettings& settings,
    NavigationReservationConflict conflict) {
    auto& agent = *replacement.agent;
    if (replacement.controller) {
        if (replacement.newRequest)
            agent.request = replacement.work.request;
        NavigationService::Implementation::installPreparedRoute(agent,
                                                                std::move(*replacement.controller),
                                                                std::move(replacement.work.route),
                                                                std::move(replacement.work.plan));
        agent.destination = replacement.work.query.goal;
    }
    agent.reservationRecoverable = false;
    agent.reservationResult = conflict;
    agent.controller.braking(settings.braking);
    agent.message.clear();
}
} // namespace beyond_the_stars::engine_detail
