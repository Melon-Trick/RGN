#pragma once
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/contact_phases/chronological_first.h>
#include <rgn/planning/coordination/contact_ranges/default_range.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/linear_separation.h>
#include <rgn/planning/coordination/reservation_spatial_bounds.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <utility>
#include <vector>
namespace rgn::coordination_detail {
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
    std::span<const NavigationTimedPoint> points() const noexcept {
        return points_;
    }
    static NavigationTimedPoint point(View view, std::size_t index) {
        auto result = view.index->points_[index];
        result.seconds = view.held && index + 1 == view.index->points_.size()
                             ? view.horizon
                             : result.seconds + view.delay;
        return result;
    }
    // End zero denotes the initial waiting segment; other ends identify real leaves.
    static std::pair<NavigationTimedPoint, NavigationTimedPoint> segment(View view,
                                                                         std::size_t end) {
        return end ? std::pair{point(view, end - 1), point(view, end)}
                   : std::pair{view.index->points_.front(), point(view, 0)};
    }
    template <class Expand>
    static std::optional<double>
    conflict(View first, View second, double radius, const Expand& expand) {
        return conflict(first, second, radius, expand, ChronologicalFirstReservationContact{});
    }
    // Composition selects the phase strategy; this adapter owns the existing indexed
    // ranges, exact leaf oracle and work charges. Borrowed callbacks never escape.
    template <class Expand, class Strategy>
    static std::optional<double> conflict(
        View first, View second, double radius, const Expand& expand, const Strategy& strategy) {
        return conflict(first, second, radius, expand, strategy, ReservationDefaultContactRange{});
    }
    template <class Expand, class Strategy, class Reduction>
    static std::optional<double> conflict(View first,
                                          View second,
                                          double radius,
                                          const Expand& expand,
                                          const Strategy& strategy,
                                          const Reduction& reduction) {
        const auto oracle = [&](ReservationContactPhase phase) {
            return compare(first,
                           phase.firstWaiting ? Range::wait() : Range::whole(first),
                           second,
                           phase.secondWaiting ? Range::wait() : Range::whole(second),
                           radius,
                           expand,
                           reduction);
        };
        static_assert(ReservationFirstContactPhaseStrategy<decltype(strategy), decltype(oracle)>);
        return strategy(first.delay > 0, second.delay > 0, oracle);
    }
    // A witness need not be the earliest contact. Guessing a time can only select
    // real segments for the unchanged oracle; a missed guess falls back completely.
    template <class Expand>
    static std::optional<double> witness(View a, View b, double radius, const Expand& expand) {
        const auto fallback = [](View first, View second, double clearance, const auto& charge) {
            return conflict(first, second, clearance, charge);
        };
        return witness(a, b, radius, expand, fallback);
    }
    template <class Expand, class Fallback>
    static std::optional<double>
    witness(View a, View b, double radius, const Expand& expand, const Fallback& fallback) {
        expand();
        if (ReservationSpatialBounds::disjoint(
                bounds(a, Range::whole(a)), bounds(b, Range::whole(b)), radius))
            return {};
        const auto chord = [](View view) {
            auto first = view.index->points_.front();
            auto last = view.index->points_[view.index->points_.size() - 2];
            first.seconds += view.delay;
            last.seconds += view.delay;
            return std::pair{first, last};
        };
        const auto [af, al] = chord(a);
        const auto [bf, bl] = chord(b);
        const double begin = std::max(af.seconds, bf.seconds);
        const double end = std::min(al.seconds, bl.seconds);
        if (end > begin) {
            const auto p = position(af, al, begin), q = position(bf, bl, begin);
            const auto r = position(af, al, end), s = position(bf, bl, end);
            const LinearSeparation separation(p, q, r, s);
            if (separation.closestSquared() <= radius * radius) {
                const double time = std::lerp(begin, end, separation.closestFraction());
                const auto ar = segmentAt(a, time, expand), br = segmentAt(b, time, expand);
                if (const auto hit = compare(a, ar, b, br, radius, expand))
                    return hit;
            }
        }
        return fallback(a, b, radius, expand);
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
    static Range segmentAt(View view, double time, const Expand& expand) {
        auto range = Range::whole(view);
        if (time < view.index->points_.front().seconds + view.delay)
            return Range::wait();
        while (!range.leaf()) {
            expand();
            const auto left = range.left();
            range = time < endpoint(view, left, true).seconds ? left : range.right();
        }
        return range;
    }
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
        return point(view, index);
    }
    static ReservationSpatialBounds bounds(View view, Range range) {
        if (range.waiting) {
            const auto p = view.index->points_.front().position;
            return ReservationSpatialBounds::segment(p, p);
        }
        return view.index->bounds_[range.node];
    }
    template <class Expand, class Reduction = ReservationDefaultContactRange>
    static std::optional<double> compare(View a,
                                         Range ar,
                                         View b,
                                         Range br,
                                         double radius,
                                         const Expand& expand,
                                         const Reduction& reduction = {}) {
        expand();
        const auto af = endpoint(a, ar, false), al = endpoint(a, ar, true);
        const auto bf = endpoint(b, br, false), bl = endpoint(b, br, true);
        if (std::min(al.seconds, bl.seconds) <= std::max(af.seconds, bf.seconds)
            || ReservationSpatialBounds::disjoint(bounds(a, ar), bounds(b, br), radius))
            return {};
        const auto firstEndpoint = [a](Range range, bool end) {
            return endpoint(a, range, end).seconds;
        };
        const auto secondEndpoint = [b](Range range, bool end) {
            return endpoint(b, range, end).seconds;
        };
        static_assert(
            ReservationContactRangeReduction<Reduction, Range, decltype(firstEndpoint), Expand>);
        static_assert(
            ReservationContactRangeReduction<Reduction, Range, decltype(secondEndpoint), Expand>);
        const double begin = std::max(af.seconds, bf.seconds),
                     end = std::min(al.seconds, bl.seconds);
        const auto reducedFirst = reduction(ar, begin, end, firstEndpoint, expand);
        const auto reducedSecond = reduction(br, begin, end, secondEndpoint, expand);
        if (reducedFirst.first != ar.first || reducedFirst.last != ar.last
            || reducedSecond.first != br.first || reducedSecond.last != br.last)
            return compare(a, reducedFirst, b, reducedSecond, radius, expand, reduction);
        if (ar.leaf() && br.leaf())
            return firstConflict(af, al, bf, bl, radius);
        if (!ar.leaf() && (br.leaf() || ar.width() >= br.width())) {
            auto first = compare(a, ar.left(), b, br, radius, expand, reduction);
            return first ? first : compare(a, ar.right(), b, br, radius, expand, reduction);
        }
        auto first = compare(a, ar, b, br.left(), radius, expand, reduction);
        return first ? first : compare(a, ar, b, br.right(), radius, expand, reduction);
    }
    std::size_t identity_;
    std::span<const NavigationTimedPoint> points_;
    std::pmr::vector<ReservationSpatialBounds> bounds_;
};
} // namespace rgn::coordination_detail
