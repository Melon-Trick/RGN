#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/coordination/reservation_spatial_bounds.h>
#include <beyond_the_stars/planning/core/query_failure.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <vector>
namespace beyond_the_stars::coordination_detail {
// Immutable per-forecast broad phase. Leaves retain the existing exact continuous oracle;
// internal nodes only reject disjoint time ranges or conservatively expanded spatial boxes.
class ReservationTrajectoryIndex {
public:
    ~ReservationTrajectoryIndex() = default;
    template <class Expand>
    ReservationTrajectoryIndex(std::span<const NavigationTimedPoint> points,
                               std::pmr::memory_resource* memory,
                               const Expand& expand,
                               std::size_t identity)
        : identity_(identity), points_(points), bounds_(memory) {
        if (points.size() < 2
            || points.size() - 1 > (std::numeric_limits<std::size_t>::max() - 1) / 2)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        bounds_.resize(2 * (points.size() - 1) - 1);
        build(0, 0, points.size() - 1, expand);
    }
    ReservationTrajectoryIndex(ReservationTrajectoryIndex&&) noexcept = default;
    ReservationTrajectoryIndex& operator=(ReservationTrajectoryIndex&&) noexcept = default;
    ReservationTrajectoryIndex(const ReservationTrajectoryIndex&) = delete;
    ReservationTrajectoryIndex& operator=(const ReservationTrajectoryIndex&) = delete;
    std::size_t identity() const noexcept {
        return identity_;
    }
    struct View {
        const ReservationTrajectoryIndex* index;
        double delay{}, horizon{};
        bool held{};
    };
    template <class Expand>
    static std::optional<double>
    conflict(View first, View second, double radius, const Expand& expand) {
        std::optional<double> result;
        const auto remember = [&](std::optional<double> hit) {
            if (hit && (!result || *hit < *result))
                result = hit;
        };
        if (first.delay > 0) {
            remember(compare(first, Range::wait(), second, Range::whole(second), radius, expand));
            if (second.delay > 0)
                remember(compare(first, Range::wait(), second, Range::wait(), radius, expand));
        }
        if (second.delay > 0)
            remember(compare(first, Range::whole(first), second, Range::wait(), radius, expand));
        remember(compare(first, Range::whole(first), second, Range::whole(second), radius, expand));
        return result;
    }

private:
    struct Range {
        std::size_t node{}, first{}, last{};
        bool waiting{};
        static Range whole(View view) {
            return {0, 0, view.index->points_.size() - 1, false};
        }
        static Range wait() {
            return {0, 0, 0, true};
        }
        bool leaf() const {
            return waiting || last - first == 1;
        }
        std::size_t width() const {
            return waiting ? 1 : last - first;
        }
        Range left() const {
            return {node + 1, first, first + (last - first) / 2, false};
        }
        Range right() const {
            const auto middle = first + (last - first) / 2;
            return {node + 2 * (middle - first), middle, last, false};
        }
    };
    template <class Expand>
    void build(std::size_t node, std::size_t first, std::size_t last, const Expand& expand) {
        expand();
        if (last - first == 1) {
            bounds_[node] =
                ReservationSpatialBounds::segment(points_[first].position, points_[last].position);
            return;
        }
        const auto middle = first + (last - first) / 2;
        const auto right = node + 2 * (middle - first);
        build(node + 1, first, middle, expand);
        build(right, middle, last, expand);
        bounds_[node] = ReservationSpatialBounds::join(bounds_[node + 1], bounds_[right]);
    }
    static NavigationTimedPoint endpoint(View view, Range range, bool end) {
        if (range.waiting) {
            auto point = view.index->points_.front();
            if (end)
                point.seconds += view.delay;
            return point;
        }
        const auto index = end ? range.last : range.first;
        auto point = view.index->points_[index];
        point.seconds = view.held && index + 1 == view.index->points_.size()
                            ? view.horizon
                            : point.seconds + view.delay;
        return point;
    }
    static ReservationSpatialBounds bounds(View view, Range range) {
        if (range.waiting) {
            const auto p = view.index->points_.front().position;
            return ReservationSpatialBounds::segment(p, p);
        }
        return view.index->bounds_[range.node];
    }
    template <class Expand>
    static std::optional<double>
    compare(View a, Range ar, View b, Range br, double radius, const Expand& expand) {
        expand();
        const auto af = endpoint(a, ar, false), al = endpoint(a, ar, true);
        const auto bf = endpoint(b, br, false), bl = endpoint(b, br, true);
        if (std::min(al.seconds, bl.seconds) <= std::max(af.seconds, bf.seconds)
            || ReservationSpatialBounds::disjoint(bounds(a, ar), bounds(b, br), radius))
            return {};
        if (ar.leaf() && br.leaf())
            return firstConflict(af, al, bf, bl, radius);
        if (!ar.leaf() && (br.leaf() || ar.width() >= br.width())) {
            auto first = compare(a, ar.left(), b, br, radius, expand);
            return first ? first : compare(a, ar.right(), b, br, radius, expand);
        }
        auto first = compare(a, ar, b, br.left(), radius, expand);
        return first ? first : compare(a, ar, b, br.right(), radius, expand);
    }
    std::size_t identity_;
    std::span<const NavigationTimedPoint> points_;
    std::pmr::vector<ReservationSpatialBounds> bounds_;
};
} // namespace beyond_the_stars::coordination_detail
