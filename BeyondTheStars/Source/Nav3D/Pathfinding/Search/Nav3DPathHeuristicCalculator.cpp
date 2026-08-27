#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DPathHeuristicCalculator.h>

#include <cmath>

namespace beyond_the_stars {

float Nav3DEuclideanHeuristic::estimate(
    Int3 from, Int3 to, float voxelSize) const noexcept {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize * std::sqrt(x * x + y * y + z * z);
}

float Nav3DManhattanHeuristic::estimate(
    Int3 from, Int3 to, float voxelSize) const noexcept {
    return voxelSize * static_cast<float>(
        std::abs(to.x - from.x) + std::abs(to.y - from.y) + std::abs(to.z - from.z));
}

} // namespace beyond_the_stars
