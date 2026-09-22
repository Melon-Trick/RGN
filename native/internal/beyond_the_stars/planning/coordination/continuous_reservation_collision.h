#pragma once
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
namespace beyond_the_stars::coordination_detail {
inline std::array<double, 3>
position(const NavigationTimedPoint& a, const NavigationTimedPoint& b, double time) {
    const double t = (time - a.seconds) / (b.seconds - a.seconds);
    return {std::lerp(static_cast<double>(a.position.x), static_cast<double>(b.position.x), t),
            std::lerp(static_cast<double>(a.position.y), static_cast<double>(b.position.y), t),
            std::lerp(static_cast<double>(a.position.z), static_cast<double>(b.position.z), t)};
}
// Solve the continuous relative-motion quadratic, not just vertex occupancy. This
// detects head-on edge swaps, crossing diagonals and partial temporal overlaps in 3D.
inline std::optional<double> firstConflict(const NavigationTimedPoint& a,
                                           const NavigationTimedPoint& b,
                                           const NavigationTimedPoint& c,
                                           const NavigationTimedPoint& d,
                                           double radius) {
    const double begin = std::max(a.seconds, c.seconds), end = std::min(b.seconds, d.seconds);
    if (end <= begin)
        return {};
    const auto p = position(a, b, begin), q = position(c, d, begin);
    const auto r = position(a, b, end), s = position(c, d, end);
    double lengthSquared = 0, dotProduct = 0, initialSquared = 0;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const double offset = p[axis] - q[axis];
        const double delta = (r[axis] - s[axis]) - offset;
        lengthSquared += delta * delta;
        dotProduct += offset * delta;
        initialSquared += offset * offset;
    }
    const double t = lengthSquared > 0 ? std::clamp(-dotProduct / lengthSquared, 0., 1.) : 0;
    double closestSquared = 0;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const double offset = std::lerp(p[axis] - q[axis], r[axis] - s[axis], t);
        closestSquared += offset * offset;
    }
    if (closestSquared > radius * radius)
        return {};
    if (initialSquared <= radius * radius)
        return begin;
    const double discriminant =
        std::max(0., dotProduct * dotProduct - lengthSquared * (initialSquared - radius * radius));
    const double first =
        lengthSquared > 0
            ? std::clamp((-dotProduct - std::sqrt(discriminant)) / lengthSquared, 0., 1.)
            : 0;
    return std::lerp(begin, end, first);
}
} // namespace beyond_the_stars::coordination_detail
