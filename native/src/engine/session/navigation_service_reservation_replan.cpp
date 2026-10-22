#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/engine/session/reservation_replacement.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/control/reservation/recovery_validation.h>
#include <rgn/motion/control/traffic/forecast.h>
#include <rgn/motion/control/traffic/schedule_score.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <chrono>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn::engine_detail {
bool ServicePlanning::usesReservations(const NavigationService& service,
                                       NavigationAgentHandle handle) {
    const auto* agent =
        service.implementation_ ? service.implementation_->resolve(handle) : nullptr;
    return agent && agent->reservationExecution.has_value();
}
// One synchronous owner for the existing prepare/admit/install contract. Inputs,
// strategies and result are borrowed under the service owner's serialization.
// Prepared/current forecasts and validation callbacks may borrow this context
// only until admission returns; they never install or escape with live authority.
struct ServicePlanning::ReservationReplanPreparation {
    ReservationReplanPreparation(NavigationService& selectedService,
                                 NavigationService::Implementation& selectedImplementation,
                                 NavigationReservations& selectedTable,
                                 std::span<const ReservationReplan> selectedRequests,
                                 const NavigationReservationRecoverySettings& selectedSettings,
                                 const std::function<PathStatus()>& selectedGenerationCheck,
                                 const ReservationAdmissionStrategy& selectedAdmission,
                                 NavigationReservationRecovery& selectedResult)
        : service(selectedService), implementation(selectedImplementation), table(selectedTable),
          requests(selectedRequests), settings(selectedSettings),
          generationCheck(selectedGenerationCheck), admission(selectedAdmission),
          result(selectedResult) {}
    ReservationReplanPreparation(const ReservationReplanPreparation&) = delete;
    ReservationReplanPreparation& operator=(const ReservationReplanPreparation&) = delete;
    ReservationReplanPreparation(ReservationReplanPreparation&&) = delete;
    ReservationReplanPreparation& operator=(ReservationReplanPreparation&&) = delete;
    ~ReservationReplanPreparation() = default;

    void run() {
        reserveStorage();
        nextRequest = implementation.nextRequest;
        if (!prepareMembers() || !admit())
            return;
        if (invalidAgent != std::numeric_limits<std::size_t>::max())
            result.failedAgent = invalidAgent;
        if (result.status != PathStatus::success)
            return;
        install();
    }

private:
    NavigationService& service;
    NavigationService::Implementation& implementation;
    NavigationReservations& table;
    std::span<const ReservationReplan> requests;
    const NavigationReservationRecoverySettings& settings;
    const std::function<PathStatus()>& generationCheck;
    const ReservationAdmissionStrategy& admission;
    NavigationReservationRecovery& result;

    // Views/closures die before their playback and replacement owners, in the
    // same reverse declaration order as the original synchronous transaction.
    std::vector<ReservationReplacement> replacements;
    std::vector<NavigationReservationRecoveryAgent> group;
    std::vector<motion_detail::RecoveryForecast> forecasts;
    std::vector<motion_detail::TrafficForecast> currentTraffic, candidateTraffic;
    NavigationMoveRequestId nextRequest{};
    std::size_t invalidAgent = std::numeric_limits<std::size_t>::max();

    void reserveStorage() {
        // Preserve allocation order/capacities before any request preparation.
        replacements.reserve(requests.size());
        group.reserve(requests.size());
        forecasts.resize(requests.size());
        currentTraffic.resize(admission ? requests.size() : 0);
        candidateTraffic.resize(admission ? requests.size() : 0);
    }
    static motion_detail::TrafficForecast
    forecastTraffic(NavigationService& playback,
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
             stamps](const NavigationMotionScheduleSettings& preview) {
                return dynamics ? NavigationService::Implementation::forecastDrivenPlayback(
                                      playback, handle, *dynamics, preview, stamps.get())
                                      .schedule
                                : NavigationService::Implementation::forecastPlayback(
                                      playback, handle, observed, preview, predict, stamps.get());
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
    }
    bool prepareTraffic(std::size_t i,
                        const ReservationReplan& request,
                        ReservationReplacement& replacement) {
        if (!admission)
            return true;
        const auto& agent = *replacement.agent;
        if (replacement.playback)
            candidateTraffic[i] = forecastTraffic(*replacement.playback, request, agent);
        if (agent.plan && (agent.plan->segmentCount() != 1 || agent.plan->departure(0))) {
            replacement.currentPlayback =
                implementation.snapshotPlayback(request.observation.agent);
            if (!replacement.currentPlayback)
                return false;
            currentTraffic[i] = forecastTraffic(*replacement.currentPlayback, request, agent);
        }
        return true;
    }
    bool prepareMember(std::size_t i) {
        result.failedAgent = i;
        const auto& request = requests[i];
        ReservationReplacement replacement;
        if (request.newRequest
            && (!nextRequest || nextRequest == std::numeric_limits<NavigationMoveRequestId>::max()))
            return false;
        const auto status = ServicePlanning::prepareReservationReplacement(
            service, request, settings, nextRequest, replacement);
        if (status != PathStatus::success) {
            result.status = status;
            result.conflict.status =
                status == PathStatus::budgetExceeded ? ReservationStatus::budgetExceeded
                : status == PathStatus::staleVolume  ? ReservationStatus::stale
                                                     : ReservationStatus::invalidRequest;
            return false;
        }
        if (request.newRequest)
            ++nextRequest;
        auto* agent = replacement.agent;
        if (!prepareTraffic(i, request, replacement))
            return false;
        replacements.push_back(std::move(replacement));
        auto& prepared = replacements.back();
        forecasts[i] = ServicePlanning::forecastReservationReplacement(prepared, request);
        group.push_back({prepared.controller ? &*prepared.controller : nullptr,
                         *agent->reservationExecution,
                         request.observation.state(),
                         request.observation.dynamics});
        return true;
    }
    bool prepareMembers() {
        for (std::size_t i = 0; i < requests.size(); ++i)
            if (!prepareMember(i))
                return false;
        return true;
    }
    PathStatus interrupt() {
        for (std::size_t i = 0; i < replacements.size(); ++i) {
            const auto& prepared = replacements[i];
            // Held entries deliberately have no prepared controller. This is
            // the existing replan contract, distinct from catalog interruption.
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
    }
    PathStatus validate() {
        // Keep external generation validation first, then interruption, then
        // candidate/current provenance after host collision/forecast callbacks.
        if (generationCheck) {
            const auto status = generationCheck();
            if (status != PathStatus::success)
                return status;
        }
        const auto status = interrupt();
        if (status != PathStatus::success)
            return status;
        for (std::size_t i = 0; i < replacements.size(); ++i) {
            const auto& prepared = replacements[i];
            if (prepared.controller
                && (!implementation.routeCurrent(prepared.work.route)
                    || (admission && !implementation.routeCurrent(prepared.agent->route)))) {
                invalidAgent = i;
                return PathStatus::staleVolume;
            }
        }
        return PathStatus::success;
    }
    bool admit() {
        if (!admission) {
            result = motion_detail::recoverMotionReservationsChecked(
                table,
                group,
                settings,
                [this] { return validate(); },
                [this] { return interrupt(); },
                forecasts);
            return true;
        }
        std::vector<NavigationReservationRecoveryAgent> current;
        current.reserve(group.size());
        for (std::size_t i = 0; i < group.size(); ++i) {
            auto observed = group[i];
            observed.controller =
                replacements[i].controller ? &replacements[i].agent->controller : nullptr;
            current.push_back(std::move(observed));
        }
        auto admitted = admission(
            current,
            group,
            [this] { return validate(); },
            [this] { return interrupt(); },
            currentTraffic,
            candidateTraffic);
        result = std::move(admitted.recovery);
        // A refusal is terminal before attribution/install. In particular, keep
        // the strategy's failedAgent even if its last callback set invalidAgent.
        return admitted.accepted;
    }
    void install() {
        for (auto& prepared : replacements)
            ServicePlanning::installReservationReplacement(prepared, settings, result.conflict);
        implementation.nextRequest = nextRequest;
    }
};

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
    ReservationReplanPreparation preparation(
        service, *implementation, table, requests, settings, generationCheck, admission, result);
    preparation.run();
    return result;
}
} // namespace rgn::engine_detail
