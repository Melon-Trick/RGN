#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/navigation_reserved_traffic.h>
#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <future>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include <bts_editor/runner.h>
#include <bts_editor/timing.h>

#include "bts_editor/actors/runtime/actor_state.h"
#include "bts_editor/scene/document.h"

namespace bts_editor {
using namespace beyond_the_stars;
struct Runner::TrafficWork {
    std::shared_ptr<Runner> planner;
    std::vector<std::size_t> indices;
    std::vector<ActorState> current;
    std::vector<double> arrivals;
    std::vector<ActorState> candidates;
    std::vector<NavigationReservationExecution> executions;
    NavigationReservedTrafficResult result;
    NavigationReservationRecoverySettings recovery;
    std::shared_ptr<const NavigationQueryPolicy> traffic;
    std::uint64_t revision{};
    double seconds{}, milliseconds{};
};

bool Runner::reconsiderReservedTraffic(const Document& document, bool asynchronous) {
    const auto& settings = document.groupTraffic;
    if (trafficBusy() || !current(document) || !traffic_ || !reservations_
        || seconds < nextGroupTrafficCheck_
        || seconds - lastGroupTrafficSwitch_ < settings.cooldownSeconds)
        return false;
    // Explicit UI/headless requests may run between ticks, after the runner's clock advanced.
    // Align the owned table with that observation before generating absolute forecast times.
    if (reservations_->advance(1, seconds) != ReservationStatus::success)
        return false;
    nextGroupTrafficCheck_ = seconds + settings.intervalSeconds;
    auto work = std::make_shared<TrafficWork>();
    work->revision = document.revision;
    work->seconds = seconds;
    work->recovery = document.reservationRecovery;
    work->recovery.step(timeStep);
    work->traffic = traffic_->capture();
    work->planner = std::make_shared<Runner>(models_);
    auto& planner = *work->planner;
    planner.navigation_.ground = navigation_.ground;
    planner.navigation_.volume = navigation_.volume;
    planner.bodyAudit_ = bodyAudit_;
    planner.reservations_ = reservations_;
    planner.seconds = seconds;
    bool supported = settings.valid() && work->recovery.valid() && !work->recovery.braking;
    for (std::size_t i = 0; i < actors_.size(); ++i) {
        const auto& actor = actors_[i];
        if (!actor.reservation)
            continue;
        const auto& policy = document.actors[i].query.policies;
        supported &= !actor.controller.isBraking() && (!actor.actions || actor.actions->canWait())
                     && !policy.generic && !policy.queryFilter && !policy.heuristicCalculator
                     && !policy.traversalCostCalculator;
        work->indices.push_back(i);
        auto controller = snapshotMotionController(actor.controller);
        if (actor.runnable && !actor.arrived && !actor.parked && !actor.actions && !controller)
            supported = false;
        ActorState current, candidate;
        for (auto* capture : {&current, &candidate}) {
            capture->position = actor.position;
            capture->velocity = actor.velocity;
            capture->acceleration = actor.acceleration;
            capture->model = actor.model;
            capture->dynamics = actor.dynamics;
            capture->physicalSupport = actor.physicalSupport;
            capture->reservation = actor.reservation;
            capture->runnable = actor.runnable;
            capture->arrived = actor.arrived;
            capture->parked = actor.parked;
            capture->groundProvider = actor.groundProvider;
        }
        current.controller = controller ? std::move(*controller) : MovementController{};
        if (actor.actions) {
            current.actions = actor.actions->snapshot();
            if (!current.actions)
                supported = false;
        }
        work->current.push_back(std::move(current));
        work->executions.push_back(*actor.reservation);
        if (actor.runnable && !actor.arrived && !actor.parked)
            candidate.targets = {actor.targets.at(actor.targetIndex)};
        work->candidates.push_back(std::move(candidate));
    }
    if (work->indices.empty())
        return false;
    auto operation = [work, snapshot = document.snapshot(), supported]() mutable {
        const auto start = std::chrono::steady_clock::now();
        auto& decision = work->result.traffic;
        decision.decision = NavigationTrafficDecision::failed;
        decision.status = PathStatus::invalidRequest;
        try {
            if (!supported || !work->traffic) {
                decision.decision = NavigationTrafficDecision::unsupported;
            } else {
                std::vector<NavigationPreparedTrafficAgent> group;
                group.reserve(work->indices.size());
                QueryControl control;
                bool valid = true;
                std::size_t currentPoints{}, candidatePoints{};
                if (work->indices.size() > work->recovery.maximumAgents) {
                    decision.status = PathStatus::budgetExceeded;
                    work->milliseconds = elapsedMilliseconds(start);
                    return work;
                }
                for (std::size_t i = 0; i < work->indices.size(); ++i) {
                    auto& candidate = work->candidates[i];
                    const auto& current = work->current[i];
                    const bool moving = !candidate.targets.empty();
                    if (moving) {
                        auto definition = snapshot.actors[work->indices[i]];
                        const auto& execution = definition.query.execution;
                        control.deadline = std::min(control.deadline, execution.deadline);
                        control.addRuntimeCancellationFlag(execution.cancellationFlag);
                        for (const auto& flag : execution.runtimeCancellationFlags)
                            control.addRuntimeCancellationFlag(flag);
                        definition.query.policies.generic = work->traffic;
                        if (!work->planner->planLeg(
                                candidate, definition, snapshot, false, false)) {
                            decision.status = candidate.route.status == PathStatus::success
                                                  ? PathStatus::noPath
                                                  : candidate.route.status;
                            valid = false;
                            break;
                        }
                    }
                    const auto& definition = snapshot.actors[work->indices[i]];
                    const auto preview = [&](const ActorState& actor,
                                             std::size_t& used,
                                             std::vector<TrajectoryConstraintStamp>& stamps) {
                        NavigationMotionSchedule result;
                        const auto remaining = work->recovery.maximumPoints - used;
                        if (remaining < (moving ? 3U : 2U)) {
                            result.status = PathStatus::budgetExceeded;
                            return result;
                        }
                        const auto config =
                            NavigationMotionScheduleSettings{}
                                .start(work->seconds)
                                .step(timeStep)
                                .steps(
                                    std::max(std::size_t{1},
                                             std::min({work->recovery.maximumSteps,
                                                       snapshot.groupTraffic.maximumForecastSteps,
                                                       remaining - 2})))
                                .hold(work->recovery.goalHoldSeconds)
                                .offset(work->executions[i].centerOffset);
                        result = actor.reservationSchedule(definition, config, nullptr, &stamps);
                        if (result.points.size() > remaining) {
                            result.status = PathStatus::budgetExceeded;
                            return result;
                        }
                        used += result.points.size();
                        return result;
                    };
                    NavigationPreparedTrafficAgent input;
                    input.maximumSpeed = definition.profile.maximumSpeed;
                    input.currentDestination = input.candidateDestination =
                        moving ? candidate.targets.front() : current.position;
                    input.current = {work->executions[i],
                                     current.observedMovement(),
                                     preview(current, currentPoints, input.currentStamps),
                                     current.reservationCanWait(definition)};
                    input.candidate = {work->executions[i],
                                       candidate.observedMovement(),
                                       preview(candidate, candidatePoints, input.candidateStamps),
                                       candidate.reservationCanWait(definition)};
                    if (input.current.schedule.status != PathStatus::success
                        || input.candidate.schedule.status != PathStatus::success) {
                        decision.status = input.current.schedule.status != PathStatus::success
                                              ? input.current.schedule.status
                                              : input.candidate.schedule.status;
                        valid = false;
                        break;
                    }
                    if (!moving)
                        input.candidateStamps = input.currentStamps;
                    const auto& points = input.candidate.schedule.points;
                    work->arrivals.push_back(points[points.size() - 2].seconds);
                    group.push_back(std::move(input));
                }
                if (valid) {
                    auto config = snapshot.groupTraffic;
                    config.forecastTimeStep = timeStep;
                    work->result = comparePreparedReservedTraffic(*work->planner->reservations_,
                                                                  group,
                                                                  *work->traffic,
                                                                  config,
                                                                  work->recovery,
                                                                  control);
                }
            }
        } catch (const std::bad_alloc&) {
            decision.decision = NavigationTrafficDecision::failed;
            decision.status = PathStatus::budgetExceeded;
        } catch (const std::exception&) {
            decision.decision = NavigationTrafficDecision::failed;
            decision.status = PathStatus::invalidRequest;
        }
        work->milliseconds = elapsedMilliseconds(start);
        return work;
    };
    // Both modes use the exact same operation and publication path.
    trafficWork_ =
        std::async(asynchronous ? std::launch::async : std::launch::deferred, std::move(operation));
    if (!asynchronous)
        static_cast<void>(finishReservedTraffic(document, true));
    return true;
}

bool Runner::finishReservedTraffic(const Document& document, bool wait) {
    if (!trafficWork_.valid())
        return true;
    if (!wait && trafficWork_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return false;
    auto work = trafficWork_.get();
    if (!current(document) || document.revision != work->revision || seconds != work->seconds
        || reservations_ != work->planner->reservations_)
        return true;
    auto& result = work->result.traffic;
    if (result.decision == NavigationTrafficDecision::replaced) {
        for (const auto index : work->indices) {
            const auto& execution = document.actors[index].query.execution;
            if (execution.cancellationRequested()
                || std::chrono::steady_clock::now() >= execution.deadline) {
                result.decision = NavigationTrafficDecision::failed;
                result.status = execution.cancellationRequested() ? PathStatus::cancelled
                                                                  : PathStatus::timedOut;
                break;
            }
        }
    }
    if (result.decision == NavigationTrafficDecision::replaced) {
        try {
            std::vector<NavigationReservationRequest> requests;
            requests.reserve(work->indices.size());
            for (std::size_t i = 0; i < work->indices.size(); ++i)
                requests.push_back({work->executions[i].identity,
                                    work->executions[i].radius + work->recovery.trackingMargin,
                                    work->result.candidate.schedules[i].points});
            const auto admitted = reservations_->reserveAll(1, requests);
            if (admitted.status != ReservationStatus::success) {
                result.decision = NavigationTrafficDecision::failed;
                result.status = admitted.status == ReservationStatus::budgetExceeded
                                    ? PathStatus::budgetExceeded
                                    : PathStatus::noPath;
            } else {
                static_assert(std::is_nothrow_move_assignable_v<MovementController>);
                static_assert(std::is_nothrow_move_assignable_v<PathResult>);
                static_assert(std::is_nothrow_move_assignable_v<std::optional<QueryPathPolicy>>);
                for (std::size_t i = 0; i < work->indices.size(); ++i) {
                    auto& actor = actors_[work->indices[i]];
                    auto& candidate = work->candidates[i];
                    if (!candidate.targets.empty()) {
                        if (actor.actions)
                            actor.previousActions += actor.actions->completedActions();
                        actor.actions = std::move(candidate.actions);
                        actor.actionPosition.reset();
                        actor.actionState.reset();
                        actor.actionSupport.reset();
                        actor.landed = false;
                        actor.controller = std::move(candidate.controller);
                        actor.route = std::move(candidate.route);
                        actor.effectiveQuery = std::move(candidate.effectiveQuery);
                        actor.preview = std::move(candidate.preview);
                        actor.queryMs = candidate.queryMs;
                    }
                    const auto& points = work->result.candidate.schedules[i].points;
                    actor.actionReservationStart =
                        seconds + (points[points.size() - 2].seconds - work->arrivals[i]);
                    actor.reservedPoints = std::move(work->result.candidate.schedules[i].points);
                    actor.reservationResult = admitted;
                    ++actor.routeRevision;
                    ++actor.trafficSwitches;
                    actor.lastTrafficSwitch = seconds;
                }
                lastGroupTrafficSwitch_ = seconds;
            }
        } catch (const std::bad_alloc&) {
            result.decision = NavigationTrafficDecision::failed;
            result.status = PathStatus::budgetExceeded;
        }
    }
    for (const auto index : work->indices) {
        auto& actor = actors_[index];
        actor.trafficResult = result;
        actor.trafficMs = work->milliseconds;
        ++actor.trafficChecks;
    }
    return true;
}
} // namespace bts_editor
