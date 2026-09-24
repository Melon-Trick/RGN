#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>

#include <chrono>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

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
                                    const std::function<PathStatus()>& generationCheck) {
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
        bool newRequest{};
    };
    std::vector<Replacement> replacements;
    replacements.reserve(requests.size());
    std::vector<NavigationReservationRecoveryAgent> group;
    group.reserve(requests.size());
    auto nextRequest = implementation->nextRequest;
    for (std::size_t i = 0; i < requests.size(); ++i) {
        result.failedAgent = i;
        const auto& request = requests[i];
        auto* agent = implementation->resolve(request.observation.agent);
        if (!agent || !agent->reservationExecution || agent->observation.noLocomotion
            || agent->actionExecution || agent->planningCancellation || !request.settings.valid()
            || !request.observation.observed.valid()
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
                               request.observation.observed.position,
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
            if (!work.plan || work.plan->segmentCount() != 1 || work.plan->departure(0))
                return result;
            replacement.controller.emplace(agent->profile, agent->controllerSettings);
            if (!replacement.controller->setMotionPlan(*work.plan))
                return result;
        }
        replacements.push_back(std::move(replacement));
        const auto& prepared = replacements.back();
        group.push_back({prepared.controller ? &*prepared.controller : nullptr,
                         *agent->reservationExecution,
                         request.observation.observed});
    }
    // Preview can invoke host collision constraints too. Check every captured generation and
    // cancellation after those callbacks, immediately before the shared table publication.
    std::size_t invalidAgent = std::numeric_limits<std::size_t>::max();
    const auto admissionControl = [&]() {
        if (generationCheck) {
            const auto status = generationCheck();
            if (status != PathStatus::success)
                return status;
        }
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
    result = motion_detail::recoverMotionReservationsChecked(
        table,
        group,
        settings,
        [&]() {
            const auto status = admissionControl();
            if (status != PathStatus::success)
                return status;
            for (std::size_t i = 0; i < replacements.size(); ++i) {
                if (replacements[i].controller
                    && !implementation->routeCurrent(replacements[i].work.route)) {
                    invalidAgent = i;
                    return PathStatus::staleVolume;
                }
            }
            return PathStatus::success;
        },
        admissionControl);
    if (invalidAgent != std::numeric_limits<std::size_t>::max())
        result.failedAgent = invalidAgent;
    if (result.status != PathStatus::success)
        return result;
    static_assert(std::is_nothrow_move_assignable_v<MovementController>);
    static_assert(std::is_nothrow_move_assignable_v<MultiDomainPathResult>);
    static_assert(std::is_nothrow_move_assignable_v<std::optional<MotionPlan>>);
    for (auto& prepared : replacements) {
        auto& agent = *prepared.agent;
        if (prepared.controller) {
            if (prepared.newRequest)
                agent.request = prepared.work.request;
            agent.controller = std::move(*prepared.controller);
            agent.route = std::move(prepared.work.route);
            agent.plan = std::move(prepared.work.plan);
            agent.destination = prepared.work.query.goal;
            agent.segmentIndex = agent.observedEdge = 0;
            agent.observationSeconds = 0;
            agent.observedProgress.reset();
            agent.replanRequired = false;
            agent.state = NavigationServiceState::followingPath;
            agent.pathStatus = PathStatus::success;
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
