#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::trajectory_detail {
namespace {
std::pair<Vec3, Vec3> interior(Vec3 incoming, Vec3 outgoing, float a, float b, float tangentScale) {
    // Nonuniform Catmull-Rom derivative for t[i+1]-t[i] = sqrt(chord length).
    // Convert the shared parameter derivative to each span's local [0,1].
    const float before = std::sqrt(a), after = std::sqrt(b);
    const auto derivative =
        (incoming / before - (incoming + outgoing) / (before + after) + outgoing / after)
        * tangentScale;
    return {derivative * before, derivative * after};
}
} // namespace
Tangents catmullRomTangents(const std::vector<Vec3>& points, float tangentScale) {
    return localTangents(points, tangentScale, interior);
}
} // namespace beyond_the_stars::trajectory_detail
