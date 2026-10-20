#pragma once

#include <rgn/framework/math/detail/binary64_interval.h>
#include <rgn/framework/math/nonnegative_float_bounds.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace rgn::framework_detail {
/// Strict separation certificate, not a closest-point calculation. Project the
/// finite primitive binary64 points onto one Cartesian plane. Distance to that
/// infinite projected line bounds distance to the complete 3D segment from below.
/// Only a positive outward-interval proof returns true; false means unknown, never
/// intersection. Invalid/nonfinite input, a degenerate projected direction or an
/// unsupported floating environment declines the certificate. Touching policy and
/// any exact fallback remain with the caller. Radius is the unchanged complete
/// primitive scalar, including every reserve already supplied by that caller.
///
/// Three dimensions and three candidate planes: O(1) time/auxiliary memory per
/// pair, no allocation, callback, retained state or rounding-mode mutation. For C
/// chords against B bodies this leaves O(C*B) broad visits and the worst-case narrow
/// work unchanged; it only removes proven false candidates. This implementation
/// recomputes direction per pair; it claims no cache or asymptotic improvement.
/// Arithmetic may raise floating status flags. Caller admission, control checks,
/// exact arithmetic, terrain callbacks and allocation/reclamation keep their costs.
/// Proofs/work reduction: test/benchmarks/reports/stationary-projected-bound-20261020/README.md.
[[nodiscard]] inline bool separatedFromProjectedLine(const std::array<double, 3>& from,
                                                     const std::array<double, 3>& to,
                                                     const std::array<double, 3>& point,
                                                     double radius) noexcept {
    const auto finite = [](const auto& value) {
        return std::ranges::all_of(value,
                                   [](double coordinate) { return std::isfinite(coordinate); });
    };
    if (!NonnegativeFloatBounds::supported() || !NonnegativeFloatBounds::valid(radius)
        || !finite(from) || !finite(to) || !finite(point))
        return false;

    using interval_detail::Interval;
    const std::array direction{to[0] - from[0], to[1] - from[1], to[2] - from[2]};
    // Structural Cartesian planes. Approximate lengths choose a proposal only:
    // overflow/ties can choose a weaker plane but cannot certify separation.
    constexpr std::array planes{std::array<std::size_t, 2>{0, 1},
                                std::array<std::size_t, 2>{0, 2},
                                std::array<std::size_t, 2>{1, 2}};
    auto axes = planes.front();
    const auto squareLength = [&](const auto& plane) {
        return direction[plane[0]] * direction[plane[0]]
               + direction[plane[1]] * direction[plane[1]];
    };
    auto best = squareLength(axes);
    for (std::size_t i = 1; i < planes.size(); ++i)
        if (const auto candidate = squareLength(planes[i]); candidate > best) {
            axes = planes[i];
            best = candidate;
        }
    const auto a = axes[0], b = axes[1];
    const auto dx = Interval::point(to[a]) - Interval::point(from[a]);
    const auto dy = Interval::point(to[b]) - Interval::point(from[b]);
    const auto x = Interval::point(point[a]) - Interval::point(from[a]);
    const auto y = Interval::point(point[b]) - Interval::point(from[b]);
    const auto cross = dx * y - dy * x;
    const auto norm = dx.squared() + dy.squared();
    const auto left = cross.squared();
    const auto right = Interval::point(radius).squared() * norm;
    // No square root/division and no rounded projected point. A zero-containing
    // enclosure, overflow ambiguity or one-ULP uncertainty falls through to narrow.
    return norm.valid() && norm.low > 0 && left.valid() && right.valid() && left.low > right.high;
}
} // namespace rgn::framework_detail
