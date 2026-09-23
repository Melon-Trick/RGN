#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::trajectory_detail {
namespace {
std::pair<Vec3, Vec3> interior(Vec3 incoming, Vec3 outgoing, float a, float b, float tangentScale) {
    auto tangent = (incoming + outgoing) * (.5F * tangentScale);
    const float limit = 2 * std::min(a, b);
    if (tangent.length() > limit)
        tangent = tangent.normalized(0) * limit;
    return {tangent, tangent};
}
} // namespace
Tangents hermiteTangents(const std::vector<Vec3>& points, float tangentScale) {
    return localTangents(points, tangentScale, interior);
}
} // namespace beyond_the_stars::trajectory_detail
