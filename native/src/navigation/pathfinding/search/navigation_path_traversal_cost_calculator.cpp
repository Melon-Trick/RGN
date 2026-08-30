#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/navigation/volume/volume.h>

namespace beyond_the_stars {

float NavigationEuclideanTraversalCost::cost(const Volume& volume,
                                             Int3 from,
                                             Int3 to) const noexcept {
    return distance(volume.voxelCenter(from), volume.voxelCenter(to));
}

} // namespace beyond_the_stars
