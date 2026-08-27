#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DPathTraversalCostCalculator.h>

namespace beyond_the_stars {

float Nav3DEuclideanTraversalCost::cost(
    const Volume& volume, Int3 from, Int3 to) const noexcept {
    return distance(volume.voxelCenter(from), volume.voxelCenter(to));
}

} // namespace beyond_the_stars
