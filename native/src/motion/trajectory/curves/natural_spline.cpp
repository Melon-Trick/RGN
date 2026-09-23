#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <cstddef>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::trajectory_detail {
Tangents naturalSplineTangents(const std::vector<Vec3>& points, float tangentScale) {
    Tangents result(points.size());
    if (points.size() < 2)
        return result;
    // Thomas solve of the C2 interpolation equations with zero endpoint second
    // derivatives. Chord-length parameters avoid giving a tiny span the same
    // parameter duration as a long one. Normalize each row for scale independence.
    std::vector<float> upper(points.size(), 0.F);
    std::vector<Vec3> rhs(points.size());
    std::vector<float> intervals(points.size() - 1);
    for (std::size_t i = 0; i < intervals.size(); ++i) {
        intervals[i] = distance(points[i], points[i + 1]);
        if (intervals[i] == 0)
            return result; // Coincident knots have no regular interpolating derivative.
    }
    upper.at(0) = .5F;
    rhs.at(0) = (points[1] - points[0]) * (1.5F / intervals.front());
    for (std::size_t i = 1; i < points.size(); ++i) {
        const bool last = i + 1 == points.size();
        const float before = intervals[i - 1];
        const float after = last ? 0.F : intervals[i];
        const float lower = last ? 1.F : after / (before + after);
        const float upperWeight = last ? 0.F : before / (before + after);
        const float diagonal = 2.F - lower * upper[i - 1];
        upper[i] = upperWeight / diagonal;
        auto difference = (points[i] - points[i - 1]) * (lower / before);
        if (!last)
            difference += (points[i + 1] - points[i]) * (upperWeight / after);
        rhs[i] = (difference * 3 - rhs[i - 1] * lower) / diagonal;
    }
    for (std::size_t i = points.size() - 1; i > 0; --i)
        rhs[i - 1] -= rhs[i] * upper[i - 1];
    for (std::size_t i = 0; i < points.size(); ++i) {
        auto tangent = rhs[i] * tangentScale;
        const auto previous = i == 0 ? 0 : i - 1;
        const auto next = i + 1 == points.size() ? i : i + 1;
        const float before =
            i == 0 ? distance(points[i], points[next]) : distance(points[i], points[previous]);
        const float after = next == i ? before : distance(points[i], points[next]);
        const auto incoming = i == 0 ? points[next] - points[i] : points[i] - points[previous];
        const auto outgoing = next == i ? incoming : points[next] - points[i];
        if (dot(tangent, incoming) < 0 || dot(tangent, outgoing) < 0)
            tangent = (incoming.normalized(0) + outgoing.normalized(0)) * (.5F * tangentScale);
        // Limit overshoot on strongly nonuniform chords. As with collision repairs,
        // limiting preserves the shared tangent, but not the natural spline's C2 property.
        const float limit = 2;
        if (tangent.length() > limit)
            tangent = tangent.normalized(0) * limit;
        result[i] = {tangent * before, tangent * after};
    }
    return result;
}
} // namespace beyond_the_stars::trajectory_detail
