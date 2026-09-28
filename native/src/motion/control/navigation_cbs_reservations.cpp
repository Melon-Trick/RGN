#include <beyond_the_stars/motion/control/navigation_cbs_reservations.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_cbs_scheduler.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>
#include <beyond_the_stars/navigation/foundation/distance.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/coordination/cbs_frontier.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {
using Failure = query_detail::QueryFailure;
ReservationStatus reservationFailure(PathStatus status) {
    if (status == PathStatus::budgetExceeded)
        return ReservationStatus::budgetExceeded;
    if (status == PathStatus::staleVolume)
        return ReservationStatus::stale;
    if (status == PathStatus::noPath)
        return ReservationStatus::conflict;
    return ReservationStatus::invalidRequest;
}
struct Node {
    explicit Node(std::pmr::memory_resource* memory) : delays(memory) {}
    std::pmr::vector<std::size_t> delays;
    std::size_t cost{}, serial{};
};
struct Greater {
    bool operator()(const std::shared_ptr<Node>& a, const std::shared_ptr<Node>& b) const {
        return a->cost != b->cost ? a->cost > b->cost : a->serial > b->serial;
    }
};
void check(const QueryControl& control) {
    const auto status = query_detail::interruptionStatus(control);
    if (status != PathStatus::success)
        throw Failure(status);
}
bool canWait(const NavigationPreparedReservation& agent,
             const NavigationReservationRecoverySettings& recovery) {
    return recovery.delayDeparture && !recovery.braking && agent.canWait
           && agent.observed.velocity == Vec3{} && agent.observed.acceleration == Vec3{};
}
void shifted(std::span<const NavigationTimedPoint> source,
             double delay,
             double horizon,
             std::pmr::vector<NavigationTimedPoint>& points) {
    points.clear();
    points.reserve(source.size() + (delay > 0 ? 1 : 0));
    if (delay > 0)
        points.push_back(source.front());
    for (const auto& point : source)
        points.push_back({point.position, point.seconds + delay});
    points.back().seconds = horizon;
}
std::optional<double> collision(std::span<const NavigationTimedPoint> first,
                                std::span<const NavigationTimedPoint> second,
                                double radius,
                                const std::function<void()>& expand) {
    std::size_t a{}, b{};
    while (a + 1 < first.size() && b + 1 < second.size()) {
        expand();
        const auto conflict = coordination_detail::firstConflict(
            first[a], first[a + 1], second[b], second[b + 1], radius);
        if (conflict)
            return conflict;
        if (first[a + 1].seconds < second[b + 1].seconds)
            ++a;
        else
            ++b;
    }
    return std::nullopt;
}
} // namespace

NavigationReservationRecovery coordination_detail::ReservationCbsScheduler::preview(
    const NavigationReservations& table,
    std::span<const NavigationPreparedReservation> agents,
    const NavigationReservationRecoverySettings& recovery,
    const NavigationReservationCbsSettings& settings,
    const QueryControl& control,
    const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    if (!settings.valid())
        return result;
    std::shared_lock lock(table.mutex_);
    const NavigationReservationInfo stamp{
        table.revision_, table.seconds_, table.reservations_.size(), table.pointCount_};
    RetainedMemoryBudget localBudget(settings.maximumBytes);
    // Two admission ledgers compose without a second allocation or a per-block registry.
    const auto sharedBudget = control.memoryBudget ? control.memoryBudget : settings.memoryBudget;
    foundation_detail::BudgetMemoryResource sharedMemory(sharedBudget ? *sharedBudget
                                                                      : localBudget);
    foundation_detail::BudgetMemoryResource localMemory(
        localBudget,
        foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
        sharedBudget ? &sharedMemory : std::pmr::get_default_resource());
    auto* memory = &localMemory;
    if (const auto invalid =
            motion_detail::invalidPreparedReservations(table, agents, recovery, stamp, memory))
        return *invalid;
    std::size_t expanded{}, admitted{};
    const auto expand = [&]() {
        check(control);
        if (admissionControl) {
            const auto status = admissionControl();
            if (status != PathStatus::success)
                throw Failure(status);
        }
        if (expanded >= settings.maximumExpansions)
            throw Failure(PathStatus::budgetExceeded);
        ++expanded;
    };
    const double maximumDelay =
        static_cast<double>(table.settings_.maximumDelaySteps) * table.settings_.delayStepSeconds;
    const double quantum =
        std::ceil(table.settings_.delayStepSeconds / static_cast<double>(recovery.timeStep))
        * static_cast<double>(recovery.timeStep);
    const double rawSteps = std::floor(maximumDelay / quantum);
    if (!std::isfinite(maximumDelay) || !std::isfinite(quantum) || quantum <= 0
        || !std::isfinite(rawSteps)
        || rawSteps >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
        return result;
    const auto delaySteps =
        std::min(table.settings_.maximumDelaySteps, static_cast<std::size_t>(rawSteps));
    if (delaySteps > std::numeric_limits<std::size_t>::max() / agents.size())
        return result;
    double horizon = stamp.seconds;
    for (const auto& agent : agents) {
        const auto& points = agent.schedule.points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            expand();
            if (!points[i].position.finite() || !std::isfinite(points[i].seconds)
                || (i > 0 && points[i].seconds <= points[i - 1].seconds))
                return result;
        }
        horizon = std::max(horizon, points.back().seconds);
    }
    horizon += static_cast<double>(delaySteps) * quantum;
    if (!std::isfinite(horizon))
        return result;
    // Neither departure time nor route timing can separate coincident initial or held goals.
    for (std::size_t a = 0; a < agents.size(); ++a)
        for (std::size_t b = a + 1; b < agents.size(); ++b) {
            expand();
            const auto separation =
                static_cast<double>(agents[a].execution.radius + recovery.trackingMargin)
                + static_cast<double>(agents[b].execution.radius + recovery.trackingMargin);
            const auto& first = agents[a].schedule.points;
            const auto& second = agents[b].schedule.points;
            const bool initial =
                geometry_detail::distanceDouble(first.front().position, second.front().position)
                <= separation;
            if (initial
                || geometry_detail::distanceDouble(first.back().position, second.back().position)
                       <= separation) {
                result.status = PathStatus::noPath;
                result.conflict = {ReservationStatus::conflict,
                                   agents[b].execution.identity,
                                   initial ? stamp.seconds : horizon};
                return result;
            }
        }
    std::pmr::vector<std::uint64_t> owners(memory);
    for (const auto& agent : agents)
        owners.push_back(agent.execution.identity);
    std::ranges::sort(owners);
    std::size_t thirdAgents{}, thirdPoints{};
    for (const auto& [identity, reservation] : table.reservations_)
        if (!std::ranges::binary_search(owners, identity)) {
            ++thirdAgents;
            thirdPoints += reservation.points.size();
        }
    if (thirdAgents > table.settings_.maximumAgents || thirdPoints > table.settings_.maximumPoints
        || agents.size() > table.settings_.maximumAgents - thirdAgents)
        throw Failure(PathStatus::budgetExceeded);
    const auto maximumPoints =
        std::min(recovery.maximumPoints, table.settings_.maximumPoints - thirdPoints);
    std::pmr::vector<NavigationTimedPoint> scratch(memory);
    const auto earliest = [&](std::size_t agentIndex,
                              std::size_t first) -> std::optional<std::size_t> {
        const auto& agent = agents[agentIndex];
        const auto maximum = canWait(agent, recovery) ? delaySteps : 0;
        for (auto tick = first; tick <= maximum; ++tick) {
            expand();
            shifted(agent.schedule.points, static_cast<double>(tick) * quantum, horizon, scratch);
            bool safe = true;
            for (const auto& [identity, reservation] : table.reservations_) {
                if (std::ranges::binary_search(owners, identity))
                    continue;
                const auto hit =
                    collision(scratch,
                              reservation.points,
                              static_cast<double>(agent.execution.radius + recovery.trackingMargin)
                                  + static_cast<double>(reservation.radius),
                              expand);
                if (hit) {
                    result.conflict = {ReservationStatus::conflict, identity, *hit};
                    safe = false;
                    break;
                }
            }
            if (safe)
                return tick;
        }
        return std::nullopt;
    };
    CbsFrontier<std::shared_ptr<Node>, std::pmr::vector<std::size_t>, Greater, std::less<>>
        frontier(settings.maximumNodes, admitted, memory);
    const auto makeNode = [&]() {
        return std::allocate_shared<Node>(std::pmr::polymorphic_allocator<Node>(memory), memory);
    };
    auto root = makeNode();
    root->delays.reserve(agents.size());
    for (std::size_t a = 0; a < agents.size(); ++a) {
        const auto tick = earliest(a, 0);
        if (!tick) {
            result.status = PathStatus::noPath;
            return result;
        }
        root->delays.push_back(*tick);
        if (*tick > std::numeric_limits<std::size_t>::max() - root->cost)
            throw Failure(PathStatus::budgetExceeded);
        root->cost += *tick;
    }
    frontier.admit(root->delays);
    frontier.push(std::move(root));
    std::pmr::vector<std::pmr::vector<NavigationTimedPoint>> trajectories(memory);
    trajectories.resize(agents.size());
    while (!frontier.empty()) {
        expand();
        auto node = frontier.pop();
        std::size_t points{};
        for (std::size_t a = 0; a < agents.size(); ++a) {
            shifted(agents[a].schedule.points,
                    static_cast<double>(node->delays[a]) * quantum,
                    horizon,
                    trajectories[a]);
            if (trajectories[a].size() > maximumPoints - points)
                throw Failure(PathStatus::budgetExceeded);
            points += trajectories[a].size();
        }
        std::optional<std::pair<std::size_t, std::size_t>> conflict;
        for (std::size_t a = 0; a < agents.size() && !conflict; ++a)
            for (std::size_t b = a + 1; b < agents.size(); ++b) {
                const auto hit = collision(
                    trajectories[a],
                    trajectories[b],
                    static_cast<double>(agents[a].execution.radius + recovery.trackingMargin)
                        + static_cast<double>(agents[b].execution.radius + recovery.trackingMargin),
                    expand);
                if (hit) {
                    conflict = {a, b};
                    result.conflict = {
                        ReservationStatus::conflict, agents[b].execution.identity, *hit};
                    break;
                }
            }
        if (!conflict) {
            // Admit output payload before standard-vector allocation. The result owns it
            // after this synchronous call; the input is borrowed throughout the search.
            if (points > std::numeric_limits<std::size_t>::max() / sizeof(NavigationTimedPoint)
                || agents.size()
                       > std::numeric_limits<std::size_t>::max() / sizeof(NavigationMotionSchedule))
                throw Failure(PathStatus::budgetExceeded);
            const auto pointBytes = points * sizeof(NavigationTimedPoint);
            const auto scheduleBytes = agents.size() * sizeof(NavigationMotionSchedule);
            if (scheduleBytes > std::numeric_limits<std::size_t>::max() - pointBytes)
                throw Failure(PathStatus::budgetExceeded);
            const auto bytes = pointBytes + scheduleBytes;
            auto outputCharge = localBudget.tryReserve(bytes);
            if (!outputCharge)
                throw Failure(PathStatus::budgetExceeded);
            auto sharedCharge = sharedBudget ? sharedBudget->tryReserve(bytes)
                                             : std::optional<RetainedMemoryBudget::Reservation>{};
            if (sharedBudget && !sharedCharge)
                throw Failure(PathStatus::budgetExceeded);
            result.schedules.reserve(agents.size());
            for (std::size_t a = 0; a < agents.size(); ++a) {
                NavigationMotionSchedule schedule;
                schedule.status = PathStatus::success;
                schedule.steps = agents[a].schedule.steps;
                schedule.terminal = agents[a].schedule.terminal;
                schedule.points.assign(trajectories[a].begin(), trajectories[a].end());
                result.schedules.push_back(std::move(schedule));
            }
            check(control);
            result.status = PathStatus::success;
            result.conflict = {};
            return result;
        }
        for (const auto agent : {conflict->first, conflict->second}) {
            if (node->delays[agent] == delaySteps)
                continue;
            const auto tick = earliest(agent, node->delays[agent] + 1);
            if (!tick)
                continue;
            auto child = makeNode();
            child->delays = node->delays;
            child->delays[agent] = *tick;
            const auto remainingCost = node->cost - node->delays[agent];
            if (*tick > std::numeric_limits<std::size_t>::max() - remainingCost)
                throw Failure(PathStatus::budgetExceeded);
            child->cost = remainingCost + *tick;
            if (!frontier.admit(child->delays))
                continue;
            child->serial = admitted;
            frontier.push(std::move(child));
        }
    }
    result.status = PathStatus::noPath;
    return result;
}

namespace {
NavigationReservationRecovery previewChecked(const NavigationReservations& table,
                                             std::span<const NavigationPreparedReservation> agents,
                                             const NavigationReservationRecoverySettings& recovery,
                                             const NavigationReservationCbsSettings& settings,
                                             const QueryControl& control,
                                             const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    try {
        result = coordination_detail::ReservationCbsScheduler::preview(
            table, agents, recovery, settings, control, admissionControl);
        if (result.status == PathStatus::success)
            return result;
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
    }
    result.conflict.status = reservationFailure(result.status);
    return result;
}
} // namespace
NavigationReservationRecovery
previewCbsMotionReservations(const NavigationReservations& table,
                             std::span<const NavigationPreparedReservation> agents,
                             const NavigationReservationRecoverySettings& recovery,
                             const NavigationReservationCbsSettings& settings,
                             const QueryControl& control) {
    return previewChecked(table, agents, recovery, settings, control, {});
}
NavigationReservationRecovery motion_detail::publishCbsMotionReservationsChecked(
    NavigationReservations& table,
    std::span<const NavigationPreparedReservation> agents,
    const NavigationReservationRecoverySettings& recovery,
    const NavigationReservationCbsSettings& settings,
    const QueryControl& control,
    const std::function<PathStatus()>& beforePublication,
    const std::function<PathStatus()>& admissionControl) {
    auto result = previewChecked(table, agents, recovery, settings, control, admissionControl);
    if (result.status != PathStatus::success)
        return result;
    try {
        // Preview's returned payload becomes caller-owned. During publication admit it again
        // together with request storage; table transaction payload retains its own point quota.
        std::size_t bytes{};
        const auto account = [&](std::size_t count, std::size_t size) {
            if (count > (std::numeric_limits<std::size_t>::max() - bytes) / size)
                throw Failure(PathStatus::budgetExceeded);
            bytes += count * size;
        };
        account(result.schedules.capacity(), sizeof(NavigationMotionSchedule));
        for (const auto& schedule : result.schedules)
            account(schedule.points.capacity(), sizeof(NavigationTimedPoint));
        account(agents.size(), sizeof(NavigationReservationRequest));
        if (bytes > settings.maximumBytes)
            throw Failure(PathStatus::budgetExceeded);
        const auto sharedBudget =
            control.memoryBudget ? control.memoryBudget : settings.memoryBudget;
        auto publicationCharge = sharedBudget ? sharedBudget->tryReserve(bytes)
                                              : std::optional<RetainedMemoryBudget::Reservation>{};
        if (sharedBudget && !publicationCharge)
            throw Failure(PathStatus::budgetExceeded);
        std::vector<NavigationReservationRequest> requests;
        requests.reserve(agents.size());
        for (std::size_t a = 0; a < agents.size(); ++a)
            requests.push_back({agents[a].execution.identity,
                                agents[a].execution.radius + recovery.trackingMargin,
                                result.schedules[a].points});
        check(control);
        for (const auto* callback : {&beforePublication, &admissionControl}) {
            if (*callback) {
                const auto status = (*callback)();
                if (status != PathStatus::success)
                    throw Failure(status);
            }
        }
        result.conflict = table.reserveAll(agents.front().execution.revision, requests);
        result.status = motion_detail::reservationPathStatus(result.conflict.status);
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = PathStatus::budgetExceeded;
    } catch (const std::length_error&) {
        result.status = PathStatus::budgetExceeded;
    }
    if (result.status != PathStatus::success) {
        result.conflict.status = reservationFailure(result.status);
        result.schedules.clear();
    }
    return result;
}
NavigationReservationRecovery
publishCbsMotionReservations(NavigationReservations& table,
                             std::span<const NavigationPreparedReservation> agents,
                             const NavigationReservationRecoverySettings& recovery,
                             const NavigationReservationCbsSettings& settings,
                             const QueryControl& control) {
    return motion_detail::publishCbsMotionReservationsChecked(
        table, agents, recovery, settings, control, {}, {});
}
} // namespace beyond_the_stars
