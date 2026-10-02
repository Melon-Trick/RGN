#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn {
class Volume;
}

namespace rgn::pathfinding_detail {

[[nodiscard]] PathResult executePathQuery(const Volume& volume,
                                          Vec3 start,
                                          Vec3 goal,
                                          const QueryOptions& options,
                                          SearchAlgorithm algorithm);

} // namespace rgn::pathfinding_detail
