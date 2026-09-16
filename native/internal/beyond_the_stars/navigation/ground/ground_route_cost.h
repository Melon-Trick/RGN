#pragma once
#include <beyond_the_stars/planning/core/query_options.h>

#include <ground_query.h>

namespace beyond_the_stars {
// A separate bounded query owns wall-distance scratch: nesting a distance query into the
// active A* query would overwrite its node pool. The default distance route allocates none.
struct RouteCostContext {
    btsGroundQueryNavMeshQuery clearance;
    btsGroundQueryQueryFilter wallFilter;
    const TraversalPolicy& policy;
    float bakedRadius;
    RouteCostContext(const TraversalPolicy& selected, float radius)
        : policy(selected), bakedRadius(radius) {}
    static float cost(const void* data,
                      const float* from,
                      const float* to,
                      btsGroundQueryPolyRef reference,
                      const btsGroundQueryPoly* polygon,
                      float base);
};
} // namespace beyond_the_stars
