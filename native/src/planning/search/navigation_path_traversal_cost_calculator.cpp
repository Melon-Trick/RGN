#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/search/navigation_path_traversal_cost_calculator.h>
#include <rgn/world/volume/volume.h>

namespace rgn {

float NavigationEuclideanTraversalCost::cost(const Volume& volume,
                                             Int3 from,
                                             Int3 to) const noexcept {
    return distance(volume.voxelCenter(from), volume.voxelCenter(to));
}

} // namespace rgn
