#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/motion/control/traffic_forecast.h>
#include <beyond_the_stars/motion/control/traffic_schedule_score.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <chrono>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine_detail {
bool ServicePlanning::usesReservations(const NavigationService& service,
                                       NavigationAgentHandle handle) {
    const auto* agent =
        service.implementation_ ? service.implementation_->resolve(handle) : nullptr;
    return agent && agent->reservationExecution.has_value();
}
NavigationReservationRecovery
ServicePlanning::replanReservations(NavigationService& service,
                                    NavigationReservations& table,
                                    std::span<const ReservationReplan> requests,
                                    const NavigationReservationRecoverySettings& settings,
                                    const std::function<PathStatus()>& generationCheck,
                                    const ReservationAdmissionStrategy& admission) {
    NavigationReservationRecovery result;
    auto* implementation = service.implementation_.get();
    if (!implementation || !settings.valid() || requests.empty())
        return result;
    if (requests.size() > settings.maximumAgents) {
        result.status = PathStatus::budgetExceeded;
        result.conflict.status = ReservationStatus::budgetExceeded;
        return result;
    }
    struct Replacement {
        NavigationService::Implementation::Agent* agent{};
        Work work;
        std::optional<MovementController> controller;
        std::unique_ptr<NavigationService> playback, currentPlayback;
        bool newRequest{};
    };
    std::vector<Replacement> replacements;
    replacements.reserve(requests.size());
    std::vector<NavigationReservationRecoveryAgent> group;
    group.reserve(requests.size());
    std::vector<motion_detail::RecoveryForecast> forecasts(requests.size());
    std::vector<motion_detail::TrafficForecast> currentTraffic(admission ? requests.size() : 0),
        candidateTraffic(admission ? requests.size() : 0);
    const auto forecastTraffic = [](NavigationService& playback,
                                    const ReservationReplan& request,
                                    const NavigationService::Implementation::Agent& agent) {
        auto stamps = std::make_shared<std::vector<TrajectoryConstraintStamp>>();
        const auto plan = playback.motionPlan(request.observation.agent);
        motion_detail::TrafficForecast forecast;
        forecast.destination = plan->path().points.back().position;
        forecast.motion = {
            [&playback,
             handle = request.observation.agent,
             observed = request.observation.observed,
             predict = request.observation.actionPrediction,
             dynamics = request.observation.dynamics,
             stamps](const NavigationMotionScheduleSettings& settings) {
                return dynamics ? NavigationService::Implementation::forecastDrivenPlayback(
                                      playback, handle, *dynamics, settings, stamps.get())
                                      .schedule
                                : NavigationService::Implementation::forecastPlayback(
                                      playback, handle, observed, settings, predict, stamps.get());
            },
            true};
        forecast.score = [stamps,
                          speed = agent.profile.maximumSpeed,
                          offset = agent.reservationExecution->centerOffset](auto points,
                                                                             const auto& traffic,
                                                                             const auto& control,
                                                                             double& seconds) {
            return motion_detail::scoreTrafficSchedule(
                {points, {}, speed, offset, *stamps}, traffic, control, seconds);
        };
        return forecast;
    };
    auto nextRequest = implementation->nextRequest;
    for (std::size_t i = 0; i < requests.size(); ++i) {
        result.failedAgent = i;
        const auto& request = requests[i];
        auto* agent = implementation->resolve(request.observation.agent);
        if (!agent || !agent->reservationExecution || agent->observation.noLocomotion
            || agent->actionExecution || agent->planningCancellation || !request.settings.valid()
            || (request.observation.dynamics && request.observation.actionPrediction)
            || !request.observation.valid()
            || (request.destination && !request.destination->finite()))
            return result;
        Replacement replacement;
        replacement.agent = agent;
        replacement.newRequest = request.newRequest;
        if (request.newRequest
            && (!request.destination || !nextRequest
                || nextRequest == std::numeric_limits<NavigationMoveRequestId>::max()))
            return result;
        if (request.destination) {
            auto& work = replacement.work;
            work = prepareGoal(service,
                               request.observation.agent,
                               request.observation.state().position,
                               *request.destination,
                               request.settings);
            work.request = request.newRequest ? nextRequest++ : agent->request;
            const auto refused = [&](PathStatus status) {
                result.status = status;
                result.conflict.status =
                    status == PathStatus::budgetExceeded ? ReservationStatus::budgetExceeded
                    : status == PathStatus::staleVolume  ? ReservationStatus::stale
                                                         : ReservationStatus::invalidRequest;
            };
            if (work.route.query.status != PathStatus::success) {
                refused(work.route.query.status);
                return result;
            }
            if (work.query.pathfinding.execution.cancellationRequested()) {
                refused(PathStatus::cancelled);
                return result;
            }
            if (std::chrono::steady_clock::now() >= work.query.pathfinding.execution.deadline) {
                refused(PathStatus::timedOut);
                return result;
            }
            if (!implementation->routeCurrent(work.route)) {
                refused(PathStatus::staleVolume);
                return result;
            }
            if (work.plan && work.plan->status() == MotionPlanStatus::budgetExceeded) {
                refused(PathStatus::budgetExceeded);
                return result;
            }
            if (!work.plan)
                return result;
            const bool composite = work.plan->segmentCount() != 1 || work.plan->departure(0);
            if (composite) {
                if (settings.braking)
                    return result;
                replacement.playback = implementation->snapshotPlayback(
                    request.observation.agent, &work.route, &*work.plan, work.request);
                if (!replacement.playback)
                    return result;
                replacement.controller = snapshotMotionController(
                    replacement.playback->implementation_->resolve(request.observation.agent)
                        ->controller);
                if (!replacement.controller)
                    return result;
                forecasts[i] = {
                    [&,
                     i,
                     handle = request.observation.agent,
                     observed = request.observation.observed,
                     predict = request.observation.actionPrediction,
                     dynamics = request.observation.dynamics](
                        const NavigationMotionScheduleSettings& preview) {
                        return dynamics ? NavigationService::Implementation::forecastDrivenPlayback(
                                              *replacements[i].playback, handle, *dynamics, preview)
                                              .schedule
                                        : replacements[i].playback->playbackSchedule(
                                              handle, observed, preview, predict);
                    },
                    true};
            } else {
                replacement.controller.emplace(agent->profile, agent->controllerSettings);
                if (!replacement.controller->setMotionPlan(*work.plan))
                    return result;
            }
        }
        if (admission) {
            if (replacement.playback)
                candidateTraffic[i] = forecastTraffic(*replacement.playback, request, *agent);
            if (agent->plan && (agent->plan->segmentCount() != 1 || agent->plan->departure(0))) {
                replacement.currentPlayback =
                    implementation->snapshotPlayback(request.observation.agent);
                if (!replacement.currentPlayback)
                    return result;
                currentTraffic[i] = forecastTraffic(*replacement.currentPlayback, request, *agent);
            }
        }
        replacements.push_back(std::move(replacement));
        const auto& prepared = replacements.back();
        group.push_back({prepared.controller ? &*prepared.controller : nullptr,
                         *agent->reservationExecution,
                         request.observation.state(),
                         request.observation.dynamics});
    }
    // Preview can invoke host collision constraints too. Check every captured generation and
    // cancellation after those callbacks, immediately before the shared table publication.
    std::size_t invalidAgent = std::numeric_limits<std::size_t>::max();
    const auto admissionControl = [&]() {
        for (std::size_t i = 0; i < replacements.size(); ++i) {
            const auto& prepared = replacements[i];
            if (!prepared.controller)
                continue;
            invalidAgent = i;
            const auto& execution = prepared.work.query.pathfinding.execution;
            if (execution.cancellationRequested())
                return PathStatus::cancelled;
            if (std::chrono::steady_clock::now() >= execution.deadline)
                return PathStatus::timedOut;
        }
        invalidAgent = std::numeric_limits<std::size_t>::max();
        return PathStatus::success;
    };
    const auto validate = [&]() {
        if (generationCheck) {
            const auto status = generationCheck();
            if (status != PathStatus::success)
                return status;
        }
        const auto status = admissionControl();
        if (status != PathStatus::success)
            return status;
        for (std::size_t i = 0; i < replacements.size(); ++i) {
            const auto& prepared = replacements[i];
            if (prepared.controller
                && (!implementation->routeCurrent(prepared.work.route)
                    || (admission && !implementation->routeCurrent(prepared.agent->route)))) {
                invalidAgent = i;
                return PathStatus::staleVolume;
            }
        }
        return PathStatus::success;
    };
    if (admission) {
        std::vector<NavigationReservationRecoveryAgent> current;
        current.reserve(group.size());
        for (std::size_t i = 0; i < group.size(); ++i) {
            auto observed = group[i];
            observed.controller =
                replacements[i].controller ? &replacements[i].agent->controller : nullptr;
            current.push_back(std::move(observed));
        }
        auto admitted =
            admission(current, group, validate, admissionControl, currentTraffic, candidateTraffic);
        result = std::move(admitted.recovery);
        if (!admitted.accepted)
            return result;
    } else {
        result = motion_detail::recoverMotionReservationsChecked(
            table, group, settings, validate, admissionControl, forecasts);
    }
    if (invalidAgent != std::numeric_limits<std::size_t>::max())
        result.failedAgent = invalidAgent;
    if (result.status != PathStatus::success)
        return result;
    for (auto& prepared : replacements) {
        auto& agent = *prepared.agent;
        if (prepared.controller) {
            if (prepared.newRequest)
                agent.request = prepared.work.request;
            beyond_the_stars::NavigationService::Implementation::installPreparedRoute(
                agent,
                std::move(*prepared.controller),
                std::move(prepared.work.route),
                std::move(prepared.work.plan));
            agent.destination = prepared.work.query.goal;
        }
        agent.reservationRecoverable = false;
        agent.reservationResult = result.conflict;
        agent.controller.braking(settings.braking);
        agent.message.clear();
    }
    implementation->nextRequest = nextRequest;
    return result;
}
} // namespace beyond_the_stars::engine_detail
