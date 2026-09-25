#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_batch_scheduler.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <numeric>
#include <shared_mutex>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::coordination_detail {
std::shared_ptr<NavigationReservations>
ReservationBatchScheduler::snapshot(const NavigationReservations& table) {
    std::shared_lock lock(table.mutex_);
    auto result = std::make_shared<NavigationReservations>(table.settings_);
    result->reservations_ = table.reservations_;
    result->revision_ = table.revision_;
    result->seconds_ = table.seconds_;
    result->pointCount_ = table.pointCount_;
    return result;
}

NavigationReservationConflict
ReservationBatchScheduler::schedule(NavigationReservations& table,
                                    std::uint64_t revision,
                                    std::span<const MutableReservationRequest> requests,
                                    double quantum,
                                    std::size_t maximumPoints,
                                    std::size_t maximumPriorityOrders,
                                    const std::function<bool()>& continueSearch) {
    std::unique_lock lock(table.mutex_);
    if (revision == 0 || revision != table.revision_)
        return {ReservationStatus::stale};
    if (requests.empty() || !std::isfinite(quantum) || quantum <= 0 || maximumPriorityOrders == 0)
        return {ReservationStatus::invalidRequest};
    if (requests.size() > table.settings_.maximumAgents || requests.size() > maximumPoints / 2)
        return {ReservationStatus::budgetExceeded};
    auto settings = table.settings_;
    // Quantization must not silently enlarge the caller's maximum waiting duration.
    const double maximumDelay =
        static_cast<double>(settings.maximumDelaySteps) * settings.delayStepSeconds;
    const double delayStep = std::ceil(settings.delayStepSeconds / quantum) * quantum;
    if (!std::isfinite(maximumDelay) || !std::isfinite(delayStep) || delayStep <= 0)
        return {ReservationStatus::invalidRequest};
    const double steps = std::min(static_cast<double>(settings.maximumDelaySteps),
                                  std::floor(maximumDelay / delayStep));
    if (steps >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
        return {ReservationStatus::invalidRequest};
    settings.maximumDelaySteps = static_cast<std::size_t>(steps);
    NavigationReservations candidate(settings);
    double horizon = table.seconds_;
    std::vector<NavigationReservationRequest> views;
    views.reserve(requests.size());
    std::size_t pointCount{};
    for (const auto& request : requests) {
        if (!request.points || request.points->size() < 2 || request.agent == 0
            || !std::isfinite(request.radius) || request.radius < 0
            || request.points->front().seconds != table.seconds_)
            return {ReservationStatus::invalidRequest};
        if (request.points->size() > maximumPoints - pointCount)
            return {ReservationStatus::budgetExceeded};
        pointCount += request.points->size();
        horizon = std::max(horizon, request.points->back().seconds);
        views.push_back({request.agent, request.radius, *request.points});
    }
    const auto prepared = table.prepareBatchLocked(revision, views, candidate);
    if (prepared.status != ReservationStatus::success)
        return prepared;
    horizon += static_cast<double>(settings.maximumDelaySteps) * delayStep;
    if (!std::isfinite(horizon) || horizon <= table.seconds_)
        return {ReservationStatus::invalidRequest};
    const auto occupyStarts = [&]() -> NavigationReservationConflict {
        for (const auto& request : requests) {
            const auto position = request.points->front().position;
            const std::array hold{NavigationTimedPoint{position, table.seconds_},
                                  NavigationTimedPoint{position, horizon}};
            const auto checked =
                candidate.checkLocked(revision, request.agent, request.radius, hold);
            if (checked.status != ReservationStatus::success)
                return checked;
            candidate.commitLocked(request.agent, request.radius, hold);
        }
        return {};
    };
    const auto starts = occupyStarts();
    if (starts.status != ReservationStatus::success)
        return starts;
    for (const auto& request : requests) {
        const auto& points = *request.points;
        if (points[points.size() - 2].position != points.back().position)
            return {ReservationStatus::invalidRequest};
    }
    std::vector<std::size_t> order(requests.size());
    std::iota(order.begin(), order.end(), 0);
    NavigationReservationConflict conflict;
    for (std::size_t attempt = 0; attempt < maximumPriorityOrders; ++attempt) {
        // Every attempt starts from identical occupied starts and unchanged third-party owners.
        // Scratch does not grow with the number of permutations; nothing public is changed.
        if (attempt > 0) {
            const auto reset = table.prepareBatchLocked(revision, views, candidate);
            if (reset.status != ReservationStatus::success)
                return reset;
            const auto occupied = occupyStarts();
            if (occupied.status != ReservationStatus::success)
                return occupied;
        }
        std::vector<NavigationReservationSchedule> schedules(requests.size());
        pointCount = 0;
        for (const auto index : order) {
            if (continueSearch && !continueSearch())
                return {ReservationStatus::invalidRequest};
            const auto& request = requests[index];
            auto points = *request.points;
            // Extend the existing terminal hold without adding a knot.
            points.back().seconds = horizon;
            auto scheduled = candidate.scheduleLocked(
                revision, request.agent, request.radius, points, delayStep);
            conflict = scheduled.conflict;
            if (conflict.status != ReservationStatus::success)
                break;
            if (scheduled.points.size() > maximumPoints - pointCount) {
                conflict.status = ReservationStatus::budgetExceeded;
                break;
            }
            pointCount += scheduled.points.size();
            schedules[index] = std::move(scheduled);
        }
        if (conflict.status == ReservationStatus::success) {
            if (continueSearch && !continueSearch())
                return {ReservationStatus::invalidRequest};
            // All output storage exists before either public table or returned previews change.
            for (std::size_t i = 0; i < requests.size(); ++i)
                requests[i].points->swap(schedules[i].points);
            table.reservations_.swap(candidate.reservations_);
            table.pointCount_ = candidate.pointCount_;
            return {};
        }
        if ((conflict.status != ReservationStatus::conflict
             && conflict.status != ReservationStatus::budgetExceeded)
            || !std::next_permutation(order.begin(), order.end()))
            return conflict;
    }
    return conflict;
}
} // namespace beyond_the_stars::coordination_detail
