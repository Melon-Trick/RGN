#include <rgn/navigation/surface/surface_route_builder.h>
#include <rgn/navigation/surface/surface_route_cost.h>
#include <rgn/navigation/surface/surface_route_materialization.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/path_point_geometry.h>
#include <rgn/planning/core/query_policy_invocation.h>

#include <cstddef>
#include <span>

#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/navigation/surface/surface_graph.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/navigation_query_policy.h"
#include "rgn/planning/core/query_options.h"

namespace rgn::surface_detail {
PathResult materializeSurfaceRoute(const SurfaceGraph& graph,
                                   std::span<const std::size_t> chain,
                                   Vec3 start,
                                   Vec3 goal,
                                   const QueryOptions& options,
                                   foundation_detail::BudgetMemoryResource* memory,
                                   std::size_t expanded,
                                   float selectedCost,
                                   query_detail::QueryPolicyInvocation* policy) {
    auto reconstructed = buildSurfaceRoute(graph, chain, start, goal, options, memory);
    if (!reconstructed)
        return reconstructed;
    auto& path = reconstructed.path;
    path.expandedNodes = expanded;
    path.volumeRevision = graph.revision;
    path.length = pathLength(path);
    path.cost = path.length;
    for (std::size_t index = 1; index < chain.size(); ++index)
        path.cost += surfaceTraversalCost(
            graph, graph.patches[chain[index - 1]], graph.patches[chain[index]], options);

    for (std::size_t index = 0; index < path.points.size(); ++index)
        path_detail::annotatePointMotion(path, index, options, 1e-5F, false);
    if (policy && policy->uses(QueryPolicyOperation::traversalCost)) {
        if (chain.size() == 1) {
            QueryPolicyContext context{navigation_domains::surface, graph.source, graph.revision};
            context.from = start;
            context.to = goal;
            path.cost = policy->evaluate(context, QueryPolicyOperation::traversalCost, path.length);
        } else
            path.cost = selectedCost;
    }
    return reconstructed;
}
} // namespace rgn::surface_detail
