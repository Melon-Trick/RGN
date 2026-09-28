#pragma once
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>

namespace beyond_the_stars::query_detail {
class QueryPolicyInvocation;
}
namespace beyond_the_stars::surface_detail {
[[nodiscard]] float surfaceTraversalCost(const SurfaceGraph& graph,
                                         const SurfacePatch& from,
                                         const SurfacePatch& to,
                                         const QueryOptions& options,
                                         float base = 0);
[[nodiscard]] QueryPolicyContext
surfaceEdgeContext(const SurfaceGraph& graph, const SurfacePatch& from, const SurfacePatch& to);
[[nodiscard]] float surfaceEdgeCost(const SurfaceGraph& graph,
                                    const SurfacePatch& from,
                                    const SurfacePatch& to,
                                    const QueryOptions& options,
                                    query_detail::QueryPolicyInvocation* policy);
} // namespace beyond_the_stars::surface_detail
