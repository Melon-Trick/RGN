#pragma once
#include <rgn/navigation/surface/surface_graph.h>
#include <rgn/planning/core/navigation_query_policy.h>

namespace rgn::query_detail {
class QueryPolicyInvocation;
}
namespace rgn::surface_detail {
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
} // namespace rgn::surface_detail
