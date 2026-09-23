#include <beyond_the_stars/motion/trajectory/smoothing_algorithms.h>

#include <cstddef>
#include <vector>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::trajectory_detail {
Tangents polylineTangents(const std::vector<Vec3>& points, float) {
    return Tangents(points.size());
}
} // namespace beyond_the_stars::trajectory_detail
