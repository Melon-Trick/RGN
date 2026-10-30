#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/reservation_batch_scheduler.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace rgn::coordination_detail {
namespace {
// One borrowed input snapshot: validate shape/capacities and collect the common
// terminal horizon before any candidate scheduling. O(N) work and O(N) borrowed
// view metadata for N requests; source points stay owned by their callers.
// Allocation/reclamation costs remain separate, as in the enclosing transaction.
NavigationReservationConflict captureRequests(double seconds,
                                              std::span<const MutableReservationRequest> requests,
                                              std::size_t maximumPoints,
                                              std::vector<NavigationReservationRequest>& views,
                                              double& horizon) {
    views.reserve(requests.size());
    std::size_t pointCount{};
    for (const auto& request : requests) {
        if (!request.points || request.points->size() < 2 || request.agent == 0
            || !std::isfinite(request.radius) || request.radius < 0
            || request.points->front().seconds != seconds)
            return {ReservationStatus::invalidRequest};
        if (request.points->size() > maximumPoints - pointCount)
            return {ReservationStatus::budgetExceeded};
        pointCount += request.points->size();
        horizon = std::max(horizon, request.points->back().seconds);
        views.push_back({request.agent, request.radius, *request.points});
    }
    return {};
}
} // namespace
class ReservationBatchScheduler::Preparation final : public SerialCohortPreparation {
    NavigationReservations& table_;
    NavigationReservations& candidate_;
    std::uint64_t revision_;
    std::span<const MutableReservationRequest> requests_;
    std::span<const NavigationReservationRequest> views_;
    double delayStep_, horizon_;
    std::size_t maximumPoints_, points_{};
    const std::function<bool()>& continueSearch_;
    bool resetNeeded_{};

public:
    static NavigationReservationConflict
    occupyStarts(NavigationReservations& candidate,
                 std::uint64_t revision,
                 double seconds,
                 double horizon,
                 std::span<const MutableReservationRequest> requests) {
        for (const auto& request : requests) {
            const auto position = request.points->front().position;
            const std::array hold{NavigationTimedPoint{position, seconds},
                                  NavigationTimedPoint{position, horizon}};
            const auto checked =
                candidate.checkLocked(revision, request.agent, request.radius, hold);
            if (checked.status != ReservationStatus::success)
                return checked;
            candidate.commitLocked(request.agent, request.radius, hold);
        }
        return {};
    }

private:
    PathStatus refusal() const noexcept {
        // A finite order may need too many output knots/owners; another order
        // can fit those SAME capacities. This is candidate feasibility, not a
        // fresh work/PMR allowance. Preserve the native refusal for the caller.
        return conflict.status == ReservationStatus::conflict
                       || conflict.status == ReservationStatus::budgetExceeded
                   ? PathStatus::noPath
                   : PathStatus::invalidRequest;
    }
    PathStatus beginOrder() {
        points_ = 0;
        if (resetNeeded_) {
            conflict = table_.prepareBatchLocked(revision_, views_, candidate_);
            if (conflict.status != ReservationStatus::success)
                return PathStatus::invalidRequest;
            conflict = occupyStarts(candidate_, revision_, table_.seconds_, horizon_, requests_);
            if (conflict.status != ReservationStatus::success)
                return refusal();
        }
        resetNeeded_ = true;
        return PathStatus::success;
    }

public:
    NavigationReservationConflict conflict;
    std::vector<NavigationReservationSchedule> schedules;
    Preparation(NavigationReservations& table,
                NavigationReservations& candidate,
                std::uint64_t revision,
                std::span<const MutableReservationRequest> requests,
                std::span<const NavigationReservationRequest> views,
                double delayStep,
                double horizon,
                std::size_t maximumPoints,
                const std::function<bool()>& continueSearch)
        : table_(table), candidate_(candidate), revision_(revision), requests_(requests),
          views_(views), delayStep_(delayStep), horizon_(horizon), maximumPoints_(maximumPoints),
          continueSearch_(continueSearch), schedules(requests.size()) {}
    bool reusesPreparationPrefix() const noexcept override {
        // Legacy table scheduling rebuilds its private snapshot per order. It
        // preserves the existing departure/callback semantics; no speculative
        // table snapshots are retained merely to enable prefix reuse.
        return false;
    }
    PathStatus sourceStatus() const override {
        return PathStatus::success; // Live table is held by the enclosing unique lock.
    }
    PathStatus prepare(std::size_t member, std::span<const std::size_t> prefix) override {
        if (prefix.empty()) {
            const auto status = beginOrder();
            if (status != PathStatus::success)
                return status;
        }
        if (continueSearch_ && !continueSearch_()) {
            conflict = {ReservationStatus::invalidRequest};
            return PathStatus::invalidRequest;
        }
        const auto& request = requests_[member];
        auto points = *request.points;
        points.back().seconds = horizon_;
        auto scheduled =
            candidate_.scheduleLocked(revision_, request.agent, request.radius, points, delayStep_);
        conflict = scheduled.conflict;
        if (conflict.status != ReservationStatus::success)
            return refusal();
        if (scheduled.points.size() > maximumPoints_ - points_) {
            conflict.status = ReservationStatus::budgetExceeded;
            return PathStatus::noPath;
        }
        points_ += scheduled.points.size();
        schedules[member] = std::move(scheduled);
        return PathStatus::success;
    }
    void discard(std::size_t member) noexcept override {
        static_assert(std::is_nothrow_move_assignable_v<NavigationReservationSchedule>);
        schedules[member] = {};
        // Table scratch is private; beginOrder restores all initial holds before
        // the next preparation. Retirement allocates/calls no foreign code.
    }
    PathStatus certify(std::span<const std::size_t>) override {
        if (continueSearch_ && !continueSearch_()) {
            conflict = {ReservationStatus::invalidRequest};
            return PathStatus::invalidRequest;
        }
        return PathStatus::success;
    }
};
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
    const auto captured = captureRequests(table.seconds_, requests, maximumPoints, views, horizon);
    if (captured.status != ReservationStatus::success)
        return captured;
    const auto prepared = table.prepareBatchLocked(revision, views, candidate);
    if (prepared.status != ReservationStatus::success)
        return prepared;
    horizon += static_cast<double>(settings.maximumDelaySteps) * delayStep;
    if (!std::isfinite(horizon) || horizon <= table.seconds_)
        return {ReservationStatus::invalidRequest};
    const auto starts =
        Preparation::occupyStarts(candidate, revision, table.seconds_, horizon, requests);
    if (starts.status != ReservationStatus::success)
        return starts;
    for (const auto& request : requests) {
        const auto& points = *request.points;
        if (points[points.size() - 2].position != points.back().position)
            return {ReservationStatus::invalidRequest};
    }
    Preparation preparation(table,
                            candidate,
                            revision,
                            requests,
                            views,
                            delayStep,
                            horizon,
                            maximumPoints,
                            continueSearch);
    std::vector<std::size_t> order(requests.size());
    // Existing continuation callback remains the sole polling contract here;
    // this neutral control adds no independent deadline, observer or allowance.
    const auto preparedOrder = prepareSerialCohort(
        preparation, requests.size(), maximumPriorityOrders, order, QueryControl{});
    if (preparedOrder.status != PathStatus::success)
        return preparation.conflict.status == ReservationStatus::success
                   ? NavigationReservationConflict{ReservationStatus::budgetExceeded}
                   : preparation.conflict;
    // All output storage exists before public table or returned previews change.
    for (std::size_t i = 0; i < requests.size(); ++i)
        requests[i].points->swap(preparation.schedules[i].points);
    table.reservations_.swap(candidate.reservations_);
    table.pointCount_ = candidate.pointCount_;
    return {};
}
} // namespace rgn::coordination_detail
