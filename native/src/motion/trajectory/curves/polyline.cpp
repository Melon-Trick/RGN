#include <rgn/motion/trajectory/smoothing_algorithms.h>

#include <cstddef>
#include <vector>

#include "rgn/navigation/foundation/navigation_types.h"
namespace rgn::trajectory_detail {
Tangents polylineTangents(const std::vector<Vec3>& points, float) {
    return Tangents(points.size());
}
} // namespace rgn::trajectory_detail
