#include <beyond_the_stars/framework/memory/budget_memory_resource.h>
#include <beyond_the_stars/framework/memory/retained_memory_budget.h>
#include <beyond_the_stars/motion/control/navigation_reservation_cbs_settings.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/reservation_candidate_validation.h>
#include <beyond_the_stars/motion/control/reservation_cbs_control.h>
#include <beyond_the_stars/motion/control/reservation_cbs_option_domain.h>
#include <beyond_the_stars/motion/control/reservation_cbs_relative_domain.h>
#include <beyond_the_stars/motion/control/reservation_cbs_scheduler.h>
#include <beyond_the_stars/motion/control/reservation_cbs_search.h>
#include <beyond_the_stars/motion/control/reservation_departure_search.h>
#include <beyond_the_stars/motion/control/reservation_relative_conflicts.h>
#include <beyond_the_stars/navigation/foundation/distance.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_conflict_cache.h>
#include <beyond_the_stars/planning/coordination/reservation_contact_band.h>
#include <beyond_the_stars/planning/coordination/reservation_trajectory_index.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <memory_resource>
#include <optional>
#include <shared_mutex>
#include <span>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/control/navigation_reservation_catalog.h"
#include "beyond_the_stars/motion/control/reservation_candidate_view.h"
#include "beyond_the_stars/motion/control/reservation_delay_bands.h"
#include "beyond_the_stars/motion/control/reservation_departure_options.h"

namespace beyond_the_stars {
namespace {
using Failure = query_detail::QueryFailure;
// Samples each admitted PMR allocation before vector growth releases old storage.
class PeakResource final : public std::pmr::memory_resource {
public:
    PeakResource(std::pmr::memory_resource& source,
                 const RetainedMemoryBudget& budget,
                 std::size_t& peak)
        : source_(source), budget_(budget), peak_(peak) {}

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        auto* result = source_.allocate(bytes, alignment);
        peak_ = std::max(peak_, budget_.used());
        return result;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        source_.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    std::pmr::memory_resource& source_;
    const RetainedMemoryBudget& budget_;
    std::size_t& peak_;
};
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
} // namespace

NavigationReservationRecovery coordination_detail::ReservationCbsScheduler::preview(
    const NavigationReservations& table,
    motion_detail::ReservationCandidateView agents,
    std::vector<std::size_t>* selectedRoutes,
    NavigationReservationCbsMetrics& metrics,
    const NavigationReservationRecoverySettings& recovery,
    const NavigationReservationCbsSettings& settings,
    const QueryControl& control,
    const std::function<PathStatus()>& admissionControl) {
    NavigationReservationRecovery result;
    if (!settings.valid()
        || (control.memoryBudget && settings.execution.memoryBudget
            && control.memoryBudget != settings.execution.memoryBudget))
        return result;
    motion_detail::checkCbsExecution(control, settings);
    std::shared_lock lock(table.mutex_);
    const NavigationReservationInfo stamp{
        table.revision_, table.seconds_, table.reservations_.size(), table.pointCount_};
    RetainedMemoryBudget localBudget(settings.maximumBytes);
    // Two admission ledgers compose without a second allocation or a per-block registry.
    const auto sharedBudget = control.memoryBudget ? control.memoryBudget : settings.sharedMemory();
    foundation_detail::BudgetMemoryResource sharedMemory(sharedBudget ? *sharedBudget
                                                                      : localBudget);
    foundation_detail::BudgetMemoryResource localMemory(
        localBudget,
        foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
        sharedBudget ? &sharedMemory : std::pmr::get_default_resource());
    PeakResource measured(localMemory, localBudget, metrics.peakAdmittedBytes);
    auto* memory = &measured;
    auto& expanded = metrics.expansions;
    auto& admitted = metrics.highLevelAdmissions;
    const auto expand = [&]() {
        motion_detail::checkCbsExecution(control, settings);
        if (admissionControl) {
            const auto status = admissionControl();
            if (status != PathStatus::success)
                throw Failure(status);
        }
        if (expanded >= settings.maximumExpansions)
            throw Failure(PathStatus::budgetExceeded);
        ++expanded;
    };
    if (const auto invalid = motion_detail::invalidReservationCandidates(
            table, agents, recovery, stamp, memory, expand))
        return *invalid;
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
    for (std::size_t a = 0; a < agents.size(); ++a) {
        for (const auto& route : agents.routes(a)) {
            const auto& points = route.schedule.points;
            for (std::size_t i = 0; i < points.size(); ++i) {
                expand();
                if (!points[i].position.finite() || !std::isfinite(points[i].seconds)
                    || (i > 0 && points[i].seconds <= points[i - 1].seconds))
                    return result;
            }
            horizon = std::max(horizon, points.back().seconds);
        }
    }
    horizon += static_cast<double>(delaySteps) * quantum;
    if (!std::isfinite(horizon))
        return result;
    // Neither departure time nor route timing can separate coincident initial or held goals.
    for (std::size_t a = 0; a < agents.size(); ++a)
        for (std::size_t b = a + 1; b < agents.size(); ++b) {
            expand();
            const auto firstRoutes = agents.routes(a);
            const auto secondRoutes = agents.routes(b);
            const auto separation =
                static_cast<double>(firstRoutes.front().execution.radius + recovery.trackingMargin)
                + static_cast<double>(secondRoutes.front().execution.radius
                                      + recovery.trackingMargin);
            const auto& first = firstRoutes.front().schedule.points;
            const auto& second = secondRoutes.front().schedule.points;
            const bool initial =
                geometry_detail::distanceDouble(first.front().position, second.front().position)
                <= separation;
            if (initial
                || (!agents.destination(a) && !agents.destination(b)
                    && geometry_detail::distanceDouble(first.back().position,
                                                       second.back().position)
                           <= separation)) {
                ++metrics.conflictWitnesses;
                result.status = PathStatus::noPath;
                result.conflict = {ReservationStatus::conflict,
                                   secondRoutes.front().execution.identity,
                                   initial ? stamp.seconds : horizon};
                return result;
            }
        }
    std::pmr::vector<std::uint64_t> owners(memory);
    for (std::size_t a = 0; a < agents.size(); ++a)
        owners.push_back(agents.routes(a).front().execution.identity);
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
    using Index = coordination_detail::ReservationTrajectoryIndex;
    std::size_t indexIdentity{};
    coordination_detail::ReservationConflictCache cache(
        memory, settings.maximumNodes, settings.maximumBytes);
    const auto cachedConflict =
        [&](Index::View a, Index::View b, double radius, const auto& charge) {
            return cache.conflict(a, b, radius, charge);
        };
    std::pmr::vector<std::pmr::vector<Index>> routeIndices(memory);
    routeIndices.reserve(agents.size());
    for (std::size_t agent = 0; agent < agents.size(); ++agent) {
        const auto routes = agents.routes(agent);
        auto& indices = routeIndices.emplace_back();
        indices.reserve(routes.size());
        for (const auto& route : routes)
            indices.emplace_back(route.schedule.points, memory, expand, indexIdentity++);
    }
    struct Occupant {
        std::uint64_t identity;
        float radius;
        Index trajectory;
    };
    std::pmr::vector<Occupant> obstacles(memory);
    obstacles.reserve(thirdAgents);
    for (const auto& [identity, reservation] : table.reservations_)
        if (!std::ranges::binary_search(owners, identity))
            obstacles.push_back({identity,
                                 reservation.radius,
                                 Index(reservation.points, memory, expand, indexIdentity++)});
    using Option = motion_detail::ReservationDepartureOption;
    const auto indexed = [&](std::size_t agent, Option option) {
        return Index::View{&routeIndices[agent][option.route],
                           static_cast<double>(option.tick) * quantum,
                           horizon,
                           true};
    };
    const auto earliest = [&](std::size_t agentIndex,
                              std::optional<Option> after,
                              std::span<const coordination_detail::CbsFixedOccupancy> restrictions,
                              std::optional<Option> minimum,
                              std::optional<std::size_t> selectedRoute = std::nullopt) {
        const auto routes = agents.routes(agentIndex);
        const auto accept = [&](Option option) {
            const auto& candidate = routes[option.route];
            const auto selected = indexed(agentIndex, option);
            for (const auto& obstacle : obstacles) {
                const auto hit = cachedConflict(
                    selected,
                    {&obstacle.trajectory},
                    static_cast<double>(candidate.execution.radius + recovery.trackingMargin)
                        + static_cast<double>(obstacle.radius),
                    expand);
                if (hit) {
                    ++metrics.conflictWitnesses;
                    result.conflict = {ReservationStatus::conflict, obstacle.identity, *hit};
                    return false;
                }
            }
            for (const auto& fixed : restrictions) {
                if (fixed.agent == agentIndex)
                    continue;
                const auto& route = agents.routes(fixed.agent)[fixed.option.route];
                if (cachedConflict(
                        selected,
                        indexed(fixed.agent, fixed.option),
                        static_cast<double>(candidate.execution.radius + recovery.trackingMargin)
                            + static_cast<double>(route.execution.radius + recovery.trackingMargin),
                        expand)) {
                    ++metrics.conflictWitnesses;
                    return false;
                }
            }
            return true;
        };
        if (!after && minimum && (!selectedRoute || minimum->route == *selectedRoute)) {
            const auto& candidate = routes[minimum->route];
            const bool canWait = recovery.delayDeparture && !recovery.braking && candidate.canWait
                                 && candidate.observed.velocity == Vec3{}
                                 && candidate.observed.acceleration == Vec3{};
            if (minimum->tick <= (canWait ? delaySteps : 0) && accept(*minimum))
                return minimum;
            after = minimum;
        }
        return motion_detail::earliestReservationDeparture(
            routes,
            after,
            recovery,
            delaySteps,
            quantum,
            [&](Option option) {
                return (!minimum
                        || !motion_detail::reservationOptionBefore(
                            routes, option, *minimum, quantum))
                       && accept(option);
            },
            expand,
            selectedRoute);
    };
    const auto cost = [&](std::size_t agentIndex, Option option) {
        const auto value =
            motion_detail::reservationArrival(agents.routes(agentIndex), option, quantum)
            - stamp.seconds;
        if (!std::isfinite(value) || value < 0)
            throw Failure(PathStatus::budgetExceeded);
        return value;
    };
    const auto pairRadius = [&](std::size_t a, Option first, std::size_t b, Option second) {
        return static_cast<double>(agents.routes(a)[first.route].execution.radius
                                   + recovery.trackingMargin)
               + static_cast<double>(agents.routes(b)[second.route].execution.radius
                                     + recovery.trackingMargin);
    };
    const auto testPair =
        [&](std::size_t a, Option first, std::size_t b, Option second, const auto& query) {
            const auto hit = query(
                indexed(a, first), indexed(b, second), pairRadius(a, first, b, second), expand);
            if (hit) {
                ++metrics.conflictWitnesses;
                result.conflict = {
                    ReservationStatus::conflict, agents.routes(b).front().execution.identity, *hit};
            }
            return hit;
        };
    const auto pairConflict = [&](std::size_t a, Option first, std::size_t b, Option second) {
        return testPair(a, first, b, second, cachedConflict);
    };
    const auto validateNode = [&](std::span<const Option> options) {
        std::size_t points{};
        for (std::size_t a = 0; a < agents.size(); ++a) {
            const auto count = agents.routes(a)[options[a].route].schedule.points.size()
                               + (options[a].tick > 0 ? 1 : 0);
            if (count > maximumPoints - points)
                throw Failure(PathStatus::budgetExceeded);
            points += count;
        }
    };
    coordination_detail::CbsSearchContext context{agents.size(),
                                                  settings.maximumNodes,
                                                  admitted,
                                                  static_cast<std::pmr::memory_resource*>(memory),
                                                  earliest,
                                                  pairConflict,
                                                  cost,
                                                  expand,
                                                  validateNode};
    coordination_detail::CbsSearchResult solved(memory);
    if (coordination_detail::ReservationDelayBands::supported(
            agents, delaySteps, quantum, horizon, stamp.seconds, expand)) {
        coordination_detail::ReservationCbsRelativeDomain domain(agents, delaySteps, memory);
        coordination_detail::ReservationRelativeConflicts relativeConflicts(
            settings.maximumNodes, settings.maximumBytes, memory);
        auto relativeContext =
            context.withConflict([&](std::size_t a, Option first, std::size_t b, Option second) {
                const auto witness = [&](std::size_t x, Option p, std::size_t y, Option q) {
                    const auto probe = [&](Index::View firstView,
                                           Index::View secondView,
                                           double radius,
                                           const auto& charge) {
                        return Index::witness(
                            firstView, secondView, radius, charge, cachedConflict);
                    };
                    return testPair(x, p, y, q, probe);
                };
                const auto enrich = [&](std::size_t x,
                                        Option p,
                                        std::size_t y,
                                        Option q,
                                        const auto& hit,
                                        std::uint64_t known,
                                        std::uint64_t hits) {
                    const auto moving = q.tick ? indexed(y, q) : indexed(x, p);
                    const auto fixed = q.tick ? indexed(x, p) : indexed(y, q);
                    return coordination_detail::ReservationContactBand::certify(
                        moving,
                        fixed,
                        pairRadius(x, p, y, q),
                        *hit,
                        quantum,
                        std::max(p.tick, q.tick),
                        delaySteps,
                        known,
                        hits,
                        expand);
                };
                return relativeConflicts.conflict(a, first, b, second, witness, expand, enrich);
            });
        solved = coordination_detail::searchReservationCbs(relativeContext, domain);
    } else
        solved.status = coordination_detail::CbsSearchStatus::restartGeneral;
    if (solved.status == coordination_detail::CbsSearchStatus::restartGeneral) {
        // Search scratch is destroyed and its live byte charges released. The same PMR ledgers,
        // recorded peak, work and node admissions remain; forbidden reclamation disables
        // host eviction callbacks under participant locks, not ordinary deallocation.
        coordination_detail::ReservationCbsOptionDomain domain;
        solved = coordination_detail::searchReservationCbs(context, domain);
    }
    if (solved.status != coordination_detail::CbsSearchStatus::success) {
        result.status = PathStatus::noPath;
        return result;
    }
    std::pmr::vector<std::pmr::vector<NavigationTimedPoint>> trajectories(memory);
    trajectories.resize(agents.size());
    std::size_t points{};
    for (std::size_t a = 0; a < agents.size(); ++a) {
        shifted(agents.routes(a)[solved.options[a].route].schedule.points,
                static_cast<double>(solved.options[a].tick) * quantum,
                horizon,
                trajectories[a]);
        points += trajectories[a].size();
    }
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
    const auto routeBytes = selectedRoutes ? agents.size() * sizeof(std::size_t) : 0;
    if (routeBytes > std::numeric_limits<std::size_t>::max() - pointBytes - scheduleBytes)
        throw Failure(PathStatus::budgetExceeded);
    const auto bytes = pointBytes + scheduleBytes + routeBytes;
    auto outputCharge = localBudget.tryReserve(bytes);
    if (!outputCharge)
        throw Failure(PathStatus::budgetExceeded);
    auto sharedCharge = sharedBudget ? sharedBudget->tryReserve(bytes)
                                     : std::optional<RetainedMemoryBudget::Reservation>{};
    if (sharedBudget && !sharedCharge)
        throw Failure(PathStatus::budgetExceeded);
    metrics.peakAdmittedBytes = std::max(metrics.peakAdmittedBytes, localBudget.used());
    result.schedules.reserve(agents.size());
    if (selectedRoutes)
        selectedRoutes->reserve(agents.size());
    for (std::size_t a = 0; a < agents.size(); ++a) {
        NavigationMotionSchedule schedule;
        schedule.status = PathStatus::success;
        schedule.steps = agents.routes(a)[solved.options[a].route].schedule.steps;
        schedule.terminal = agents.routes(a)[solved.options[a].route].schedule.terminal;
        schedule.points.assign(trajectories[a].begin(), trajectories[a].end());
        result.schedules.push_back(std::move(schedule));
        if (selectedRoutes)
            selectedRoutes->push_back(solved.options[a].route);
    }
    motion_detail::checkCbsExecution(control, settings);
    result.status = PathStatus::success;
    metrics.totalArrivalSeconds = solved.cost;
    result.conflict = {};
    return result;
}
} // namespace beyond_the_stars
