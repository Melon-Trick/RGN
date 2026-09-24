#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/planning/coordination/formation_layout.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_failure.h"
#include "beyond_the_stars/planning/core/query_interruption.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars::engine_detail {
ServicePlanning::FormationWork
ServicePlanning::assignFormation(NavigationService& service,
                                 std::span<const ReservationReplan> requests,
                                 const NavigationTransform& frame,
                                 const NavigationFormationSettings& formation,
                                 const NavigationReservationRecoverySettings& recovery,
                                 std::span<const NavigationFormationSlot> supplied) {
    FormationWork result;
    auto& output = result.placement;
    output.shape = formation.shape;
    auto* implementation = service.implementation_.get();
    if (!implementation || requests.empty() || !frame.valid() || !formation.valid()
        || !recovery.valid() || recovery.braking)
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
                || !request.observation.observed.valid() || !request.settings.valid())
                throw Failure{PathStatus::invalidRequest};
            const float radius = agent->reservationExecution->radius + recovery.trackingMargin;
            if (!std::isfinite(radius))
                throw Failure{PathStatus::invalidRequest};
            maximumRadius = std::max(maximumRadius, radius);
            agents.push_back({i + 1,
                              request.observation.observed.position,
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
        for (std::size_t row = 0; row < agents.size(); ++row) {
            const auto& request = requests[row];
            for (std::size_t column = 0; column < slots.size(); ++column) {
                check();
                const auto& slot = slots[column];
                if (!slot.valid())
                    throw Failure{PathStatus::invalidRequest};
                if (slot.clearance < agents[row].radius)
                    continue;
                auto work = prepareGoal(service,
                                        request.observation.agent,
                                        request.observation.observed.position,
                                        slot.position,
                                        request.settings);
                if (work.route.query.status == PathStatus::noPath
                    || work.route.query.status == PathStatus::partial)
                    continue;
                if (work.route.query.status != PathStatus::success)
                    throw Failure{work.route.query.status};
                if (work.plan && work.plan->status() == MotionPlanStatus::budgetExceeded)
                    throw Failure{PathStatus::budgetExceeded};
                // The physical execution contract currently covers one continuous kinematic span.
                if (!work.plan || work.plan->segmentCount() != 1 || work.plan->departure(0))
                    continue;
                MovementController controller(runtime[row]->profile,
                                              runtime[row]->controllerSettings);
                if (!controller.setMotionPlan(*work.plan))
                    continue;
                const auto forecast = buildMotionSchedule(controller,
                                                          request.observation.observed,
                                                          NavigationMotionScheduleSettings{}
                                                              .step(recovery.timeStep)
                                                              .steps(recovery.maximumSteps)
                                                              .hold(recovery.goalHoldSeconds));
                if (forecast.status == PathStatus::noPath)
                    continue;
                if (forecast.status != PathStatus::success)
                    throw Failure{forecast.status};
                if (forecast.points.empty())
                    throw Failure{PathStatus::invalidRequest};
                // Endpoint projection may produce a valid route beside a blocked slot. Such a
                // route is useful to ordinary navigation but cannot satisfy this assignment.
                if (distance(forecast.terminal.position, slot.position)
                    > runtime[row]->controllerSettings.waypointTolerance)
                    continue;
                costs[row * slots.size() + column] = forecast.points.back().seconds;
            }
        }
        check();
        auto config = formation;
        config.layout(NavigationFormationShape::custom);
        config.maximumEvaluations -= output.evaluations;
        if (!config.maximumEvaluations)
            throw Failure{PathStatus::budgetExceeded};
        auto matched = formation_detail::place(agents, frame, config, slots, costs, execution);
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
