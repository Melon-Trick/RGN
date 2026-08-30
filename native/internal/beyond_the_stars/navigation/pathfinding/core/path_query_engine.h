#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {
class Volume;
}

namespace beyond_the_stars::pathfinding_detail {

[[nodiscard]] PathResult executePathQuery(const Volume& volume,
                                          Vec3 start,
                                          Vec3 goal,
                                          const QueryOptions& options,
                                          SearchAlgorithm algorithm);

} // namespace beyond_the_stars::pathfinding_detail
