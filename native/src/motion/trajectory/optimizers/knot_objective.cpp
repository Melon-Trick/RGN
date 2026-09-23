#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"
namespace beyond_the_stars::trajectory_detail {
namespace {
float bend(Vec3 a, Vec3 b, Vec3 c, float scale) {
    const auto incoming = b - a, outgoing = c - b;
    const float first = incoming.length(), second = outgoing.length();
    if (first <= std::numeric_limits<float>::epsilon() * scale
        || second <= std::numeric_limits<float>::epsilon() * scale)
        return 0;
    const float angle = std::acos(std::clamp(dot(incoming / first, outgoing / second), -1.F, 1.F));
    return angle * angle * scale / (.5F * (first + second));
}
float score(const std::vector<Vec3>& points,
            std::size_t index,
            Vec3 candidate,
            const TrajectoryConstraint& constraint,
            float radius,
            const SmoothingSettings& s,
            float ceiling = std::numeric_limits<float>::infinity()) {
    const auto at = [&](std::size_t i) { return i == index ? candidate : points[i]; };
    float cost = (distance(at(index - 1), candidate) + distance(candidate, at(index + 1)))
                 / s.maximumKnotOffset;
    for (std::size_t i = std::max<std::size_t>(1, index - 1);
         i <= std::min(points.size() - 2, index + 1);
         ++i)
        cost += s.curvatureWeight * bend(at(i - 1), at(i), at(i + 1), s.maximumKnotOffset);
    if (cost >= ceiling)
        return cost;
    if (s.clearanceWeight > 0 && s.preferredClearance > 0) {
        float deficit = 0;
        for (const int sample : {0, -2, 2, -1, 1, -3, 3}) {
            const auto neighbour = sample < 0 ? at(index - 1) : at(index + 1);
            const auto point = lerp(candidate, neighbour, std::abs(static_cast<float>(sample)) / 4);
            deficit = std::max(deficit,
                               1
                                   - constraint.preferredRoom(point, radius, s.preferredClearance)
                                         / s.preferredClearance);
            if (cost + s.clearanceWeight * deficit * deficit >= ceiling)
                return ceiling;
        }
        cost += s.clearanceWeight * deficit * deficit;
    }
    return cost;
}
} // namespace
float KnotStep::score(Vec3 candidate, float ceiling) const {
    return trajectory_detail::score(
        points, index, candidate, constraint, radius, settings, ceiling);
}
void KnotStep::consider(Vec3 candidate) {
    if (!candidate.finite() || distance(candidate, anchor) > settings.maximumKnotOffset)
        return;
    const float value = score(candidate, bestScore);
    if (value < bestScore && constraint.permitsSegment(points[index - 1], candidate, radius)
        && constraint.permitsSegment(candidate, points[index + 1], radius)) {
        bestScore = value;
        best = candidate;
    }
}
} // namespace beyond_the_stars::trajectory_detail
