#pragma once
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/core/query_policy_invocation.h>

#include <ground_query.h>

namespace rgn {
// A separate bounded query owns wall-distance scratch: nesting a distance query into the
// active A* query would overwrite its node pool. The default distance route allocates none.
struct RouteCostContext {
    rgnGroundQueryNavMeshQuery clearance;
    rgnGroundQueryQueryFilter wallFilter;
    const TraversalPolicy& policy;
    float bakedRadius;
    query_detail::QueryPolicyInvocation* host{};
    QueryPolicyContext context{};
    /// Local history of a host-rejected segment, distinct from invalid costs.
    mutable bool rejectedSegment{};
    RouteCostContext(const TraversalPolicy& selected, float radius)
        : policy(selected), bakedRadius(radius) {}
    static float cost(const void* data,
                      const float* from,
                      const float* to,
                      rgnGroundQueryPolyRef reference,
                      const rgnGroundQueryPoly* polygon,
                      float base);
    static float heuristic(const void* data, const float* from, const float* to, float base);
};
} // namespace rgn
