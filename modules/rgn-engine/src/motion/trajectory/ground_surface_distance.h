#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>

namespace rgn::motion_detail::ground_surface {
// Pure XY distance predicates used by the selected-surface boundary certificate.
// Binary32 coordinates are widened before arithmetic. Every query is O(1) time
// and auxiliary storage, without allocation, callbacks, retained state or tolerance.
// Moving this calculation does not change its arithmetic or intersection semantics.
struct Point2 {
    double x;
    double y;
};

inline Point2 xy(Vec3 point) noexcept {
    return {static_cast<double>(point.x), static_cast<double>(point.y)};
}

inline double pointEdgeDistanceSquared(Point2 point, Point2 a, Point2 b) noexcept {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double px = point.x - a.x;
    const double py = point.y - a.y;
    const double lengthSquared = dx * dx + dy * dy;
    const double t =
        lengthSquared > 0.0 ? std::clamp((px * dx + py * dy) / lengthSquared, 0.0, 1.0) : 0.0;
    return (px - t * dx) * (px - t * dx) + (py - t * dy) * (py - t * dy);
}

inline double edgeDistanceSquared(Point2 a, Point2 b, Point2 c, Point2 d) noexcept {
    // Opposite-side intersection, including endpoints; collinear disjoint edges are handled by
    // endpoint distances. No division by near-parallel cross products is needed.
    const auto orientation = [](Point2 start, Point2 end, Point2 point) {
        return (end.x - start.x) * (point.y - start.y) - (end.y - start.y) * (point.x - start.x);
    };
    const double abC = orientation(a, b, c);
    const double abD = orientation(a, b, d);
    const double cdA = orientation(c, d, a);
    const double cdB = orientation(c, d, b);
    if (((abC < 0.0 && abD > 0.0) || (abC > 0.0 && abD < 0.0))
        && ((cdA < 0.0 && cdB > 0.0) || (cdA > 0.0 && cdB < 0.0)))
        return 0.0;
    return std::min({pointEdgeDistanceSquared(a, c, d),
                     pointEdgeDistanceSquared(b, c, d),
                     pointEdgeDistanceSquared(c, a, b),
                     pointEdgeDistanceSquared(d, a, b)});
}

} // namespace rgn::motion_detail::ground_surface
