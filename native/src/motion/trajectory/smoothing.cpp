#include <beyond_the_stars/motion/trajectory/smoothing.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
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
void optimizeKnots(std::vector<Vec3>& points,
                   const TrajectoryConstraint& constraint,
                   float radius,
                   const SmoothingSettings& s) {
    const auto optimizer = smoothingOptimizer(s.mode);
    if (points.size() < 2
        || (optimizer == SmoothingOptimizer::none
            && (smoothingCurve(s.mode) == SmoothingCurve::polyline
                || smoothingCurve(s.mode) == SmoothingCurve::cubicHermite)))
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
    const auto anchors = points;
    for (std::size_t pass = 0; pass < s.iterations; ++pass) {
        // Both sweep directions use the same step before the next reduction.
        const auto reduction = pass / 2 + 1;
        const float step = s.maximumKnotOffset * std::pow(.5F, static_cast<float>(reduction));
        for (std::size_t k = 1; k + 1 < points.size(); ++k) {
            const auto i = pass % 2 == 0 ? k : points.size() - 1 - k;
            const auto current = points[i];
            const auto previous = (points[i - 1] - current).normalized();
            const auto next = (points[i + 1] - current).normalized();
            const auto bisector = (previous + next).normalized();
            const auto tangent = (next - previous).normalized();
            const Vec3 axis = std::abs(tangent.z) < .9F ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
            const auto planeNormal = cross(previous, next).normalized();
            const auto lateral =
                cross(tangent, planeNormal.lengthSquared() > .5F ? planeNormal : axis).normalized();
            const auto normal = cross(tangent, lateral).normalized();
            const std::array directions{
                bisector, -bisector, tangent, -tangent, lateral, -lateral, normal, -normal};
            auto best = current;
            float bestScore = score(points, i, current, constraint, radius, s);
            const auto consider = [&](Vec3 candidate) {
                if (!candidate.finite() || distance(candidate, anchors[i]) > s.maximumKnotOffset)
                    return;
                const float value = score(points, i, candidate, constraint, radius, s, bestScore);
                if (value < bestScore && constraint.permitsSegment(points[i - 1], candidate, radius)
                    && constraint.permitsSegment(candidate, points[i + 1], radius)) {
                    bestScore = value;
                    best = candidate;
                }
            };
            if (optimizer == SmoothingOptimizer::gradientDescent) {
                // Central finite differences of the shared geometric objective. Normalize
                // the descent direction, project onto the source envelope, then backtrack.
                // Neither differentiability nor feasibility of the proposal is assumed.
                const float h = s.maximumKnotOffset / 128;
                Vec3 gradient{};
                for (const auto basis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
                    const float plus = score(points, i, current + basis * h, constraint, radius, s);
                    const float minus =
                        score(points, i, current - basis * h, constraint, radius, s);
                    gradient += basis * ((plus - minus) / (2 * h));
                }
                if (gradient.finite() && gradient.lengthSquared() > 0) {
                    float rate = s.maximumKnotOffset * .5F;
                    const auto direction = -gradient.normalized(0);
                    for (int search = 0; search < 8; ++search) {
                        auto offset = current + direction * rate - anchors[i];
                        if (offset.length() > s.maximumKnotOffset)
                            offset = offset.normalized(0) * s.maximumKnotOffset;
                        consider(anchors[i] + offset);
                        if (best != current)
                            break;
                        rate *= .5F;
                    }
                }
                points[i] = best;
                continue;
            }
            for (const auto direction : directions)
                if (direction.lengthSquared() >= .5F)
                    consider(current + direction * step);
            // The exact local chord projection is not tied to the stencil's step grid.
            // Bound its displacement by this pass's step and the original knot envelope.
            const auto chord = points[i + 1] - points[i - 1];
            if (chord.lengthSquared() > 0) {
                const float fraction = std::clamp(
                    dot(current - points[i - 1], chord) / chord.lengthSquared(), 0.F, 1.F);
                auto offset = points[i - 1] + chord * fraction - current;
                if (offset.length() > step)
                    offset = offset.normalized(0) * step;
                consider(current + offset);
            }
            points[i] = best;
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
