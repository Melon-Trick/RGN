#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>

#include <BeyondTheStars/Navigation/Volume/Volume.h>

namespace beyond_the_stars {

float NavigationEuclideanTraversalCost::cost(
    const Volume& volume, Int3 from, Int3 to) const noexcept {
    return distance(volume.voxelCenter(from), volume.voxelCenter(to));
}

} // namespace beyond_the_stars
