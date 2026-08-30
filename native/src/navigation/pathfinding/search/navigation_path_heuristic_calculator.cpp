#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_path_heuristic_calculator.h>

#include <cmath>

namespace beyond_the_stars {

float NavigationEuclideanHeuristic::estimate(Int3 from, Int3 to, float voxelSize) const noexcept {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize * std::sqrt(x * x + y * y + z * z);
}

float NavigationManhattanHeuristic::estimate(Int3 from, Int3 to, float voxelSize) const noexcept {
    return voxelSize
           * static_cast<float>(std::abs(to.x - from.x) + std::abs(to.y - from.y)
                                + std::abs(to.z - from.z));
}

} // namespace beyond_the_stars
