#include <beyond_the_stars/motion/trajectory/smoothing.h>
#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

namespace beyond_the_stars::trajectory_detail {
namespace {
void optimizeKnots(std::vector<Vec3>& points,
                   const TrajectoryConstraint& constraint,
                   float radius,
                   const SmoothingSettings& s) {
    const auto optimizer = smoothingOptimizer(s.mode);
    if (points.size() < 2
        || (optimizer == SmoothingOptimizer::none
            && !curveAlgorithm(smoothingCurve(s.mode)).compactSubdivisions))
        return;
    // Remove only collinear subdivisions whose replacement chord is permitted. This prevents
    // tessellation density from freezing a corner between two arbitrarily close neighbours.
    std::vector<Vec3> compact;
    compact.reserve(points.size());
    compact.push_back(points.front());
    std::size_t anchor = 0;
    const auto flush = [&](std::size_t end) {
        if (end > anchor + 1 && constraint.permitsSegment(points[anchor], points[end], radius)) {
            compact.push_back(points[end]);
        } else {
            compact.insert(compact.end(),
                           points.begin() + static_cast<std::ptrdiff_t>(anchor + 1),
                           points.begin() + static_cast<std::ptrdiff_t>(end + 1));
        }
        anchor = end;
    };
    for (std::size_t i = 1; i + 1 < points.size(); ++i) {
        const auto a = points[i] - points[anchor], b = points[i + 1] - points[i];
        const float lengths = a.length() * b.length();
        if (lengths > 0 && dot(a, b) > 0 && cross(a, b).length() <= lengths * 1.e-5F)
            continue;
        flush(i);
    }
    flush(points.size() - 1);
    if (compact.size() == 2 && optimizer != SmoothingOptimizer::none)
        compact.insert(compact.begin() + 1, (compact.front() + compact.back()) * .5F);
    points = std::move(compact);
    if (optimizer == SmoothingOptimizer::none)
        return;
    const auto algorithm = knotOptimizer(optimizer);
    const auto anchors = points;
    for (std::size_t pass = 0; pass < s.iterations; ++pass) {
        // Both sweep directions use the same step before the next reduction.
        const auto reduction = pass / 2 + 1;
        const float step = s.maximumKnotOffset * std::pow(.5F, static_cast<float>(reduction));
        for (std::size_t k = 1; k + 1 < points.size(); ++k) {
            const auto i = pass % 2 == 0 ? k : points.size() - 1 - k;
            KnotStep context{
                points, i, anchors[i], constraint, radius, s, step, points[i], points[i], 0};
            context.bestScore = context.score(context.current);
            algorithm(context);
            points[i] = context.best;
        }
    }
}
} // namespace
bool smoothKnots(std::vector<Vec3>& points,
                 const TrajectoryConstraint& constraint,
                 float radius,
                 const SmoothingSettings& settings) {
    if (!settings.strategy) {
        optimizeKnots(points, constraint, radius, settings);
        return true;
    }
    const auto original = points;
    const SmoothingContext context{original, constraint.stamp(), radius, settings};
    try {
        if (!(*settings.strategy)(context, points))
            return false;
    } catch (...) {
        return false;
    }
    if (points.front() != original.front() || points.back() != original.back()
        || constraint.stamp() != context.stamp)
        return false;
    for (std::size_t i = 0; i < points.size(); ++i)
        if (!points[i].finite() || distance(points[i], original[i]) > settings.maximumKnotOffset
            || !constraint.contains(points[i])
            || (i > 0 && !constraint.permitsSegment(points[i - 1], points[i], radius)))
            return false;
    return true;
}
} // namespace beyond_the_stars::trajectory_detail
