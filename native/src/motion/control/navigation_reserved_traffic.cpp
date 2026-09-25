#include <beyond_the_stars/motion/control/navigation_reserved_traffic.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/motion/control/traffic_forecast.h>
#include <beyond_the_stars/motion/control/traffic_schedule_score.h>
#include <beyond_the_stars/planning/coordination/reservation_batch_scheduler.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <limits>
#include <new>
#include <optional>
#include <span>
#include <vector>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_reservation_recovery.h"
#include "beyond_the_stars/motion/control/navigation_traffic_arbitration.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

namespace beyond_the_stars {
namespace {
std::optional<TrajectoryConstraintStamp> stamp(const MovementController* controller) {
    if (!controller || controller->isBraking())
        return std::nullopt;
    const auto* plan = controller->motionPlan();
    if (!plan || plan->segmentCount() != 1 || plan->departure(0))
        return std::nullopt;
    const auto segment = plan->segment(0);
    return segment ? segment->constraintStamp() : std::nullopt;
}
} // namespace

NavigationReservedTrafficResult
motion_detail::compareReservedTrafficChecked(const NavigationReservations& table,
                                             std::span<const NavigationReservedTrafficAgent> agents,
                                             const NavigationQueryPolicy& traffic,
                                             const NavigationTrafficSettings& settings,
                                             const NavigationReservationRecoverySettings& recovery,
                                             const QueryControl& control,
                                             std::span<const TrafficForecast> currentForecasts,
                                             std::span<const TrafficForecast> candidateForecasts) {
    NavigationReservedTrafficResult result;
    auto& decision = result.traffic;
    decision.decision = NavigationTrafficDecision::failed;
    decision.status = PathStatus::invalidRequest;
    if ((!currentForecasts.empty() && currentForecasts.size() != agents.size())
        || (!candidateForecasts.empty() && candidateForecasts.size() != agents.size()))
        return result;
    const auto custom = [](std::span<const TrafficForecast> forecasts,
                           std::size_t i) -> const TrafficForecast* {
        return !forecasts.empty() && forecasts[i].motion.predict ? &forecasts[i] : nullptr;
    };
    if (agents.empty() || !settings.valid() || !recovery.valid() || recovery.braking
        || settings.forecastTimeStep != recovery.timeStep)
        return result;
    if (agents.size() > recovery.maximumAgents) {
        decision.status = PathStatus::budgetExceeded;
        return result;
    }
    using Failure = query_detail::QueryFailure;
    try {
        const auto check = [&] { return query_detail::interruptionStatus(control); };
        if (const auto status = check(); status != PathStatus::success)
            throw Failure{status};
        for (std::size_t i = 0; i < agents.size(); ++i) {
            const auto& agent = agents[i];
            if (!agent.execution.valid() || agent.execution.table.get() != &table
                || (agent.dynamics ? !agent.dynamics->valid() : !agent.observed.valid()))
                return result;
            const auto* current = custom(currentForecasts, i);
            const auto* candidate = custom(candidateForecasts, i);
            if (!agent.current && !agent.candidate && !current && !candidate)
                continue;
            const auto destination = [&](const MovementController* controller,
                                         const TrafficForecast* forecast) -> std::optional<Vec3> {
                if (forecast)
                    return forecast->score && forecast->destination.finite() && !agent.dynamics
                               ? std::optional{forecast->destination}
                               : std::nullopt;
                return stamp(controller) && !controller->path().points.empty()
                           ? std::optional{controller->path().points.back().position}
                           : std::nullopt;
            };
            const auto oldGoal = destination(agent.current, current);
            const auto newGoal = destination(agent.candidate, candidate);
            if (!oldGoal || !newGoal || *oldGoal != *newGoal) {
                decision.decision = NavigationTrafficDecision::unsupported;
                return result;
            }
        }
        auto baseline = coordination_detail::ReservationBatchScheduler::snapshot(table);
        auto alternative = coordination_detail::ReservationBatchScheduler::snapshot(*baseline);
        std::vector<NavigationReservationRecoveryAgent> current, candidate;
        current.reserve(agents.size());
        candidate.reserve(agents.size());
        for (const auto& agent : agents) {
            auto source = agent.execution;
            source.table = baseline;
            current.push_back({agent.current, source, agent.observed, agent.dynamics});
            source.table = alternative;
            candidate.push_back({agent.candidate, source, agent.observed, agent.dynamics});
        }
        std::vector<RecoveryForecast> currentMotion(currentForecasts.empty() ? 0 : agents.size()),
            candidateMotion(candidateForecasts.empty() ? 0 : agents.size());
        for (std::size_t i = 0; i < agents.size(); ++i) {
            if (const auto* forecast = custom(currentForecasts, i))
                currentMotion[i] = forecast->motion;
            if (const auto* forecast = custom(candidateForecasts, i))
                candidateMotion[i] = forecast->motion;
        }
        auto bounded = recovery;
        bounded.maximumSteps = std::min(bounded.maximumSteps, settings.maximumForecastSteps);
        result.current = motion_detail::recoverMotionReservationsChecked(
            *baseline, current, bounded, check, check, currentMotion);
        decision.status = result.current.status;
        if (decision.status != PathStatus::success)
            return result;
        result.candidate = motion_detail::recoverMotionReservationsChecked(
            *alternative, candidate, bounded, check, check, candidateMotion);
        decision.status = result.candidate.status;
        if (decision.status != PathStatus::success)
            return result;
        const auto score = [&](const auto& group,
                               const auto& schedules,
                               std::span<const TrafficForecast> forecasts,
                               double& total) {
            for (std::size_t i = 0; i < group.size(); ++i) {
                if (schedules[i].steps
                    > std::numeric_limits<std::size_t>::max() - decision.forecastSteps)
                    throw Failure{PathStatus::budgetExceeded};
                decision.forecastSteps += schedules[i].steps;
                const auto* forecast = custom(forecasts, i);
                if (!group[i].controller && !forecast)
                    continue;
                double seconds{};
                const auto status =
                    forecast ? forecast->score(schedules[i].points, traffic, control, seconds)
                             : motion_detail::scoreTrafficSchedule(
                                   {schedules[i].points,
                                    *stamp(group[i].controller),
                                    group[i].controller->agent().maximumSpeed,
                                    group[i].execution.centerOffset,
                                    {}},
                                   traffic,
                                   control,
                                   seconds);
                if (status != PathStatus::success)
                    throw Failure{status};
                total += seconds;
                if (!std::isfinite(total))
                    throw Failure{PathStatus::invalidRequest};
            }
        };
        score(current, result.current.schedules, currentForecasts, decision.currentSeconds);
        score(candidate, result.candidate.schedules, candidateForecasts, decision.candidateSeconds);
        decision.status = check();
        if (decision.status == PathStatus::success)
            motion_detail::decideTrafficGain(decision, settings);
    } catch (const Failure& failure) {
        decision.status = failure.status;
    } catch (const std::bad_alloc&) {
        decision.status = PathStatus::budgetExceeded;
    } catch (const std::exception&) {
        decision.status = PathStatus::invalidRequest;
    } catch (...) {
        decision.status = PathStatus::invalidRequest;
    }
    return result;
}
NavigationReservedTrafficResult
compareReservedTraffic(const NavigationReservations& table,
                       std::span<const NavigationReservedTrafficAgent> agents,
                       const NavigationQueryPolicy& traffic,
                       const NavigationTrafficSettings& settings,
                       const NavigationReservationRecoverySettings& recovery,
                       const QueryControl& control) {
    return motion_detail::compareReservedTrafficChecked(
        table, agents, traffic, settings, recovery, control, {}, {});
}
} // namespace beyond_the_stars
