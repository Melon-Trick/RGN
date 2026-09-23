#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <cstddef>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/trajectory/smoothing_mode.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::trajectory_detail {
Tangents
localTangents(const std::vector<Vec3>& points, float tangentScale, InteriorTangent interior) {
    Tangents result(points.size());
    if (points.size() < 2)
        return result;
    const auto first = (points[1] - points[0]) * tangentScale;
    const auto last = (points.back() - points[points.size() - 2]) * tangentScale;
    result.front() = {first, first};
    result.back() = {last, last};
    for (std::size_t i = 1; i + 1 < points.size(); ++i) {
        const auto incoming = points[i] - points[i - 1], outgoing = points[i + 1] - points[i];
        const float before = incoming.length(), after = outgoing.length();
        if (before == 0 || after == 0)
            continue;
        result[i] = interior(incoming, outgoing, before, after, tangentScale);
    }
    return result;
}
Tangents curveTangents(const std::vector<Vec3>& points, SmoothingCurve curve, float tangentScale) {
    return curveAlgorithm(curve).tangents(points, tangentScale);
}
} // namespace beyond_the_stars::trajectory_detail
