#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/foundation/scoped_workers.h>
#include <beyond_the_stars/planning/coordination/formation_alternatives.h>
#include <beyond_the_stars/planning/coordination/formation_layout.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine_detail {
ServicePlanning::FormationWork
ServicePlanning::assignFormation(NavigationService& service,
                                 std::span<const ReservationReplan> requests,
                                 const NavigationTransform& frame,
                                 const NavigationFormationSettings& formation,
                                 const NavigationReservationRecoverySettings& recovery,
                                 std::span<const NavigationFormationSlot> supplied,
                                 std::size_t workerCount) {
    FormationWork result;
    auto& output = result.placement;
    output.shape = formation.shape;
    auto* implementation = service.implementation_.get();
    if (!implementation || requests.empty() || !frame.valid() || !formation.valid()
        || !recovery.valid() || recovery.braking || workerCount == 0)
        return result;
    if (requests.size() > formation.maximumAgents || requests.size() > recovery.maximumAgents
        || supplied.size() > formation.maximumSlots) {
        output.status = PathStatus::budgetExceeded;
        return result;
    }
    using Failure = query_detail::QueryFailure;
    try {
        std::vector<std::pair<std::shared_ptr<const INavigationProvider>, std::uint64_t>>
            generations;
        for (const auto id : implementation->planner.providerIds()) {
            const auto provider = implementation->planner.provider(id);
            const auto revision = provider ? provider->queryRevision() : std::nullopt;
            if (!revision)
                throw Failure{PathStatus::staleVolume};
            generations.emplace_back(provider, *revision);
        }
        result.generationCheck = [captured = std::move(generations)] {
            for (const auto& [provider, revision] : captured)
                if (provider->queryRevision() != revision)
                    return PathStatus::staleVolume;
            return PathStatus::success;
        };
        QueryControl execution;
        for (const auto& request : requests) {
            const auto& control = request.settings.pathfinding.execution;
            execution.deadline = std::min(execution.deadline, control.deadline);
            execution.addRuntimeCancellationFlag(control.cancellationFlag);
            for (const auto& flag : control.runtimeCancellationFlags)
                execution.addRuntimeCancellationFlag(flag);
        }
        const auto validateContext = [&] {
            const auto interruption = query_detail::interruptionStatus(execution);
            if (interruption != PathStatus::success)
                throw Failure{interruption};
            const auto status = result.generationCheck();
            if (status != PathStatus::success)
                throw Failure{status};
        };
        const auto check = [&] {
            validateContext();
            formation_detail::check(formation, execution, output);
        };
        std::vector<NavigationFormationAgent> agents;
        std::vector<const NavigationService::Implementation::Agent*> runtime;
        float maximumRadius{};
        for (std::size_t i = 0; i < requests.size(); ++i) {
            check();
            const auto& request = requests[i];
            const auto* agent = implementation->resolve(request.observation.agent);
            if (!agent || !agent->reservationExecution || agent->observation.noLocomotion
                || agent->actionExecution || agent->planningCancellation
                || !request.observation.valid() || !request.settings.valid()
                || (request.observation.dynamics && request.observation.actionPrediction))
                throw Failure{PathStatus::invalidRequest};
            const float radius = agent->reservationExecution->radius + recovery.trackingMargin;
            if (!std::isfinite(radius))
                throw Failure{PathStatus::invalidRequest};
            maximumRadius = std::max(maximumRadius, radius);
            agents.push_back({i + 1,
                              request.observation.state().position,
                              radius,
                              agent->profile.maximumSpeed,
                              request.previousSlot});
            runtime.push_back(agent);
        }
        std::vector<NavigationFormationSlot> generated;
        auto slots = supplied;
        if (formation.shape != NavigationFormationShape::custom) {
            if (!supplied.empty())
                throw Failure{PathStatus::invalidRequest};
            generated = formation_detail::generateLayout(
                agents.size(), maximumRadius, frame, formation, execution, output);
            slots = generated;
        }
        if (slots.size() < agents.size())
            throw Failure{PathStatus::noPath};
        if (slots.size() > formation.maximumSlots
            || slots.size() > (formation.maximumEvaluations - output.evaluations) / agents.size())
            throw Failure{PathStatus::budgetExceeded};
        std::vector<double> costs(agents.size() * slots.size(),
                                  std::numeric_limits<double>::infinity());
        // Admit the entire bounded matrix before launching workers. Each cell has one writer;
        // assignment, diagnostics and publication remain deterministic on the owner thread.
        output.evaluations += costs.size();
        std::atomic_size_t failedIndex{costs.size()};
        std::mutex failureMutex;
        PathStatus failureStatus{PathStatus::success};
        const auto fail = [&](std::size_t index, PathStatus status) {
            std::scoped_lock lock(failureMutex);
            if (index < failedIndex.load(std::memory_order_relaxed)) {
                failureStatus = status;
                failedIndex.store(index, std::memory_order_relaxed);
            }
        };
        const auto evaluate = [&](std::size_t index) {
            validateContext();
            const auto row = index / slots.size(), column = index % slots.size();
            const auto& request = requests[row];
            const auto& slot = slots[column];
            if (!slot.valid())
                throw Failure{PathStatus::invalidRequest};
            if (slot.clearance < agents[row].radius)
                return;
            auto work = prepareGoal(service,
                                    request.observation.agent,
                                    request.observation.state().position,
                                    slot.position,
                                    request.settings);
            if (work.route.query.status == PathStatus::noPath
                || work.route.query.status == PathStatus::partial)
                return;
            if (work.route.query.status != PathStatus::success)
                throw Failure{work.route.query.status};
            if (work.plan && work.plan->status() == MotionPlanStatus::budgetExceeded)
                throw Failure{PathStatus::budgetExceeded};
            if (!work.plan)
                return;
            const auto settings = NavigationMotionScheduleSettings{}
                                      .step(recovery.timeStep)
                                      .steps(recovery.maximumSteps)
                                      .hold(recovery.goalHoldSeconds);
            NavigationMotionSchedule forecast;
            if (work.plan->segmentCount() != 1 || work.plan->departure(0)) {
                auto playback = implementation->snapshotPlayback(
                    request.observation.agent, &work.route, &*work.plan, work.request);
                if (!playback)
                    return;
                forecast = request.observation.dynamics
                               ? NavigationService::Implementation::forecastDrivenPlayback(
                                     *playback,
                                     request.observation.agent,
                                     *request.observation.dynamics,
                                     settings)
                                     .schedule
                               : playback->playbackSchedule(request.observation.agent,
                                                            request.observation.observed,
                                                            settings,
                                                            request.observation.actionPrediction);
            } else {
                MovementController controller(runtime[row]->profile,
                                              runtime[row]->controllerSettings);
                if (!controller.setMotionPlan(*work.plan))
                    return;
                const auto& dynamics = request.observation.dynamics;
                forecast =
                    dynamics
                        ? buildDrivenSchedule(controller,
                                              *dynamics->model,
                                              dynamics->settings,
                                              dynamics->observed,
                                              settings)
                              .schedule
                        : buildMotionSchedule(controller, request.observation.state(), settings);
            }
            if (forecast.status == PathStatus::noPath)
                return;
            if (forecast.status != PathStatus::success)
                throw Failure{forecast.status};
            if (forecast.points.empty())
                throw Failure{PathStatus::invalidRequest};
            // Endpoint projection may produce a valid route beside a blocked slot. Such a
            // route is useful to ordinary navigation but cannot satisfy this assignment.
            if (distance(forecast.terminal.position, slot.position)
                > runtime[row]->controllerSettings.waypointTolerance)
                return;
            costs[row * slots.size() + column] = forecast.points.back().seconds;
        };
        std::atomic_size_t next{};
        const auto consume = [&]() noexcept {
            for (;;) {
                const auto index = next.fetch_add(1, std::memory_order_relaxed);
                if (index >= failedIndex.load(std::memory_order_relaxed))
                    return;
                try {
                    evaluate(index);
                } catch (const Failure& error) {
                    fail(index, error.status);
                } catch (const std::bad_alloc&) {
                    fail(index, PathStatus::budgetExceeded);
                } catch (const std::length_error&) {
                    fail(index, PathStatus::budgetExceeded);
                } catch (...) {
                    fail(index, PathStatus::invalidRequest);
                }
            }
        };
        foundation_detail::consumeWithWorkers(std::min(workerCount, costs.size()), consume);
        if (failureStatus != PathStatus::success)
            throw Failure{failureStatus};
        check();
        auto config = formation;
        config.layout(NavigationFormationShape::custom);
        config.maximumEvaluations -= output.evaluations;
        if (!config.maximumEvaluations)
            throw Failure{PathStatus::budgetExceeded};
        result.alternatives =
            std::make_shared<formation_detail::Alternatives>(agents, frame, config, slots, costs);
        result.control = execution;
        result.evaluationOffset = output.evaluations;
        auto matched = result.alternatives->next(execution);
        matched.evaluations += output.evaluations;
        matched.shape = output.shape;
        matched.columns = output.columns;
        matched.narrowed = output.narrowed;
        output = std::move(matched);
        validateContext();
    } catch (const Failure& error) {
        output.status = error.status;
    } catch (const std::bad_alloc&) {
        output.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        output.status = PathStatus::budgetExceeded;
    }
    if (output.status != PathStatus::success) {
        output.assignments.clear();
        output.totalCost = 0;
    }
    return result;
}
} // namespace beyond_the_stars::engine_detail
