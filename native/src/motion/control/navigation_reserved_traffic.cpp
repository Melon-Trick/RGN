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
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <utility>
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
template <class Prepare, class Score>
NavigationReservedTrafficResult
compareAlternatives(const NavigationReservations& table,
                    const NavigationTrafficSettings& settings,
                    const NavigationReservationRecoverySettings& recovery,
                    const QueryControl& control,
                    Prepare&& prepare,
                    Score&& score) {
    NavigationReservedTrafficResult result;
    auto& decision = result.traffic;
    decision.decision = NavigationTrafficDecision::failed;
    decision.status = PathStatus::invalidRequest;
    using Failure = query_detail::QueryFailure;
    try {
        const auto check = [&] { return query_detail::interruptionStatus(control); };
        if (const auto status = check(); status != PathStatus::success)
            throw Failure{status};
        auto baseline = coordination_detail::ReservationBatchScheduler::snapshot(table);
        auto alternative = coordination_detail::ReservationBatchScheduler::snapshot(*baseline);
        auto bounded = recovery;
        bounded.maximumSteps = std::min(bounded.maximumSteps, settings.maximumForecastSteps);
        result.current = prepare(*baseline, false, bounded, check);
        decision.status = result.current.status;
        if (decision.status != PathStatus::success)
            return result;
        result.candidate = prepare(*alternative, true, bounded, check);
        decision.status = result.candidate.status;
        if (decision.status != PathStatus::success)
            return result;
        score(false, result.current.schedules, decision);
        score(true, result.candidate.schedules, decision);
        decision.status = check();
        if (decision.status == PathStatus::success)
            motion_detail::decideTrafficGain(decision, settings);
    } catch (const Failure& failure) {
        decision.status = failure.status;
    } catch (const std::bad_alloc&) {
        decision.status = PathStatus::budgetExceeded;
    } catch (...) {
        decision.status = PathStatus::invalidRequest;
    }
    return result;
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
        const auto prepare = [&](NavigationReservations& snapshot,
                                 bool alternative,
                                 const NavigationReservationRecoverySettings& bounded,
                                 const auto& interruption) {
            std::vector<NavigationReservationRecoveryAgent> group;
            std::vector<RecoveryForecast> forecasts;
            const auto input = alternative ? candidateForecasts : currentForecasts;
            group.reserve(agents.size());
            if (!input.empty())
                forecasts.resize(agents.size());
            auto owner =
                std::shared_ptr<const NavigationReservations>(&snapshot, [](const auto*) {});
            for (std::size_t i = 0; i < agents.size(); ++i) {
                const auto& agent = agents[i];
                auto execution = agent.execution;
                execution.table = owner;
                group.push_back({alternative ? agent.candidate : agent.current,
                                 execution,
                                 agent.observed,
                                 agent.dynamics});
                if (const auto* forecast = custom(input, i))
                    forecasts[i] = forecast->motion;
            }
            return recoverMotionReservationsChecked(
                snapshot, group, bounded, interruption, interruption, forecasts);
        };
        const auto score = [&](bool alternative, const auto& schedules, auto& scored) {
            const auto forecasts = alternative ? candidateForecasts : currentForecasts;
            auto& total = alternative ? scored.candidateSeconds : scored.currentSeconds;
            for (std::size_t i = 0; i < agents.size(); ++i) {
                if (schedules[i].steps
                    > std::numeric_limits<std::size_t>::max() - scored.forecastSteps)
                    throw Failure{PathStatus::budgetExceeded};
                scored.forecastSteps += schedules[i].steps;
                const auto* forecast = custom(forecasts, i);
                const auto* controller = alternative ? agents[i].candidate : agents[i].current;
                if (!controller && !forecast)
                    continue;
                double seconds{};
                const auto status =
                    forecast ? forecast->score(schedules[i].points, traffic, control, seconds)
                             : scoreTrafficSchedule({schedules[i].points,
                                                     *stamp(controller),
                                                     controller->agent().maximumSpeed,
                                                     agents[i].execution.centerOffset,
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
        return compareAlternatives(table, settings, recovery, control, prepare, score);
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
NavigationReservedTrafficResult
comparePreparedReservedTraffic(const NavigationReservations& table,
                               std::span<const NavigationPreparedTrafficAgent> agents,
                               const NavigationQueryPolicy& traffic,
                               const NavigationTrafficSettings& settings,
                               const NavigationReservationRecoverySettings& recovery,
                               const QueryControl& control) {
    NavigationReservedTrafficResult invalid;
    invalid.traffic.decision = NavigationTrafficDecision::failed;
    invalid.traffic.status = PathStatus::invalidRequest;
    if (agents.empty() || !settings.valid() || !recovery.valid() || recovery.braking
        || settings.forecastTimeStep != recovery.timeStep)
        return invalid;
    if (agents.size() > recovery.maximumAgents) {
        invalid.traffic.status = PathStatus::budgetExceeded;
        return invalid;
    }
    std::size_t currentPoints{}, candidatePoints{};
    for (const auto& agent : agents) {
        const auto& a = agent.current;
        const auto& b = agent.candidate;
        if (a.schedule.points.size() > recovery.maximumPoints - currentPoints
            || b.schedule.points.size() > recovery.maximumPoints - candidatePoints
            || a.schedule.steps > std::min(recovery.maximumSteps, settings.maximumForecastSteps)
            || b.schedule.steps > std::min(recovery.maximumSteps, settings.maximumForecastSteps)) {
            invalid.traffic.status = PathStatus::budgetExceeded;
            return invalid;
        }
        currentPoints += a.schedule.points.size();
        candidatePoints += b.schedule.points.size();
        const auto& x = a.execution;
        const auto& y = b.execution;
        if (x.table.get() != &table || y.table.get() != &table || x.revision != y.revision
            || x.identity != y.identity || x.radius != y.radius || x.centerOffset != y.centerOffset
            || a.observed.position != b.observed.position
            || a.observed.velocity != b.observed.velocity
            || a.observed.acceleration != b.observed.acceleration
            || a.observed.forward != b.observed.forward || a.observed.up != b.observed.up
            || !std::isfinite(agent.maximumSpeed) || agent.maximumSpeed <= 0
            || a.schedule.points.size() < 2 || b.schedule.points.size() < 2
            || !agent.currentDestination.finite()
            || agent.currentDestination != agent.candidateDestination
            || agent.currentStamps.size() != a.schedule.points.size() - 1
            || agent.candidateStamps.size() != b.schedule.points.size() - 1)
            return invalid;
    }
    const auto prepare = [&](NavigationReservations& snapshot,
                             bool alternative,
                             const NavigationReservationRecoverySettings& bounded,
                             const auto& check) {
        std::vector<NavigationPreparedReservation> group;
        group.reserve(agents.size());
        auto owner = std::shared_ptr<const NavigationReservations>(&snapshot, [](const auto*) {});
        for (const auto& agent : agents) {
            group.push_back(alternative ? agent.candidate : agent.current);
            group.back().execution.table = owner;
        }
        return motion_detail::publishMotionReservationsChecked(
            snapshot, std::move(group), bounded, check, check);
    };
    const auto score = [&](bool alternative, const auto& schedules, auto& decision) {
        auto& total = alternative ? decision.candidateSeconds : decision.currentSeconds;
        for (std::size_t i = 0; i < agents.size(); ++i) {
            if (schedules[i].steps
                > std::numeric_limits<std::size_t>::max() - decision.forecastSteps)
                throw query_detail::QueryFailure{PathStatus::budgetExceeded};
            decision.forecastSteps += schedules[i].steps;
            const auto& agent = agents[i];
            double seconds{};
            const auto status = motion_detail::scoreTrafficSchedule(
                {schedules[i].points,
                 {},
                 agent.maximumSpeed,
                 agent.current.execution.centerOffset,
                 alternative ? agent.candidateStamps : agent.currentStamps},
                traffic,
                control,
                seconds);
            if (status != PathStatus::success)
                throw query_detail::QueryFailure{status};
            total += seconds;
            if (!std::isfinite(total))
                throw query_detail::QueryFailure{PathStatus::invalidRequest};
        }
    };
    return compareAlternatives(table, settings, recovery, control, prepare, score);
}
} // namespace beyond_the_stars
