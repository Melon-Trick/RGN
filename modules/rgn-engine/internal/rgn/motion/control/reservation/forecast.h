#pragma once

#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation/forecast_view.h>
#include <rgn/planning/coordination/points/packed_point.h>

#include <cstddef>
#include <memory_resource>
#include <span>
#include <vector>

namespace rgn::motion_detail {
/// Owned logical points with a borrowed allocator. The resource must outlive
/// this buffer and every view. Appending preserves all input primitive bits.
/// N points retain 20*N bytes of live records instead of padded native records;
/// actual capacity, allocator metadata and old/new growth overlap are distinct.
/// Read/back are O(1), append amortized O(1), worst-case growth O(N) time and
/// O(N) old/new storage; allocation/reclamation costs follow the resource contract.
/// Catalogue owners supply admitting PMR; no logical samples, clocks or quotas change.
class ForecastPointStorage {
public:
    explicit ForecastPointStorage(std::pmr::memory_resource* memory) : points_(memory) {}
    ForecastPointStorage(ForecastPointStorage&&) noexcept = default;
    ForecastPointStorage& operator=(ForecastPointStorage&&) = default;
    ForecastPointStorage(const ForecastPointStorage&) = delete;
    ForecastPointStorage& operator=(const ForecastPointStorage&) = delete;
    ~ForecastPointStorage() = default;
    void push_back(NavigationTimedPoint point) {
        points_.emplace_back(point);
    }
    [[nodiscard]] NavigationTimedPoint back() const noexcept {
        return points_.back().value();
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return points_.size();
    }
    void clear() noexcept {
        points_.clear();
    }
    [[nodiscard]] coordination_detail::ReservationPointReadView view() const noexcept {
        return coordination_detail::ReservationPointReadView(std::span{points_});
    }

private:
    std::pmr::vector<coordination_detail::PackedReservationPoint> points_;
};

/// Borrowed one-call cause receipt. Only the native rollout can certify steps;
/// foreign/action/model/allocator refusals remain none. No per-forecast cache.
enum class MotionForecastLimit {
    none,
    steps,
    points
};
/// Private forecast owner. Ordinary controller prediction fills packed storage
/// directly; existing action/driven predictors retain their raw public result
/// without a second copy. Exactly one point representation may be nonempty.
/// Metadata and storage stay at stable addresses throughout all borrowed views.
/// The raw predictor's allocation/admission contract remains with its caller.
struct MotionForecast {
    explicit MotionForecast(std::pmr::memory_resource* memory) : packed(memory) {}
    NavigationMotionSchedule metadata;
    ForecastPointStorage packed;

    [[nodiscard]] coordination_detail::ReservationPointReadView points() const noexcept {
        return metadata.points.empty()
                   ? packed.view()
                   : coordination_detail::ReservationPointReadView(metadata.points);
    }
    [[nodiscard]] ReservationScheduleReadView view() const noexcept {
        return {metadata.status, points(), metadata.terminal, metadata.steps};
    }
    void clear() noexcept {
        packed.clear();
        metadata.points.clear();
    }
};
struct PreparedMotionForecast {
    NavigationReservationExecution execution;
    MovementState observed;
    MotionForecast schedule;
    bool canWait;

    [[nodiscard]] ReservationPreparedReadView view() const noexcept {
        return {execution, observed, schedule.view(), canWait};
    }
};
} // namespace rgn::motion_detail
