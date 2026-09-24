#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/coordination/reservation_batch_scheduler.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::coordination_detail {
NavigationReservationConflict
ReservationBatchScheduler::schedule(NavigationReservations& table,
                                    std::uint64_t revision,
                                    std::span<const MutableReservationRequest> requests,
                                    double quantum,
                                    std::size_t maximumPoints) {
    std::unique_lock lock(table.mutex_);
    if (revision == 0 || revision != table.revision_)
        return {ReservationStatus::stale};
    if (requests.empty() || !std::isfinite(quantum) || quantum <= 0)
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
    for (const auto& request : requests) {
        const auto position = request.points->front().position;
        const std::array hold{NavigationTimedPoint{position, table.seconds_},
                              NavigationTimedPoint{position, horizon}};
        const auto checked = candidate.checkLocked(revision, request.agent, request.radius, hold);
        if (checked.status != ReservationStatus::success)
            return checked;
        candidate.commitLocked(request.agent, request.radius, hold);
    }
    std::vector<NavigationReservationSchedule> schedules;
    schedules.reserve(requests.size());
    pointCount = 0;
    for (const auto& request : requests) {
        auto points = *request.points;
        // A final hold is already part of every physical preview. Extend it without adding a
        // knot; the caller supplies only schedules with stationary terminal occupancy.
        if (points[points.size() - 2].position != points.back().position)
            return {ReservationStatus::invalidRequest};
        points.back().seconds = horizon;
        auto scheduled =
            candidate.scheduleLocked(revision, request.agent, request.radius, points, delayStep);
        if (scheduled.conflict.status != ReservationStatus::success)
            return scheduled.conflict;
        if (scheduled.points.size() > maximumPoints - pointCount)
            return {ReservationStatus::budgetExceeded};
        pointCount += scheduled.points.size();
        schedules.push_back(std::move(scheduled));
    }
    // All output storage exists before either the public table or returned previews change.
    for (std::size_t i = 0; i < requests.size(); ++i)
        requests[i].points->swap(schedules[i].points);
    table.reservations_.swap(candidate.reservations_);
    table.pointCount_ = candidate.pointCount_;
    return {};
}
} // namespace beyond_the_stars::coordination_detail
