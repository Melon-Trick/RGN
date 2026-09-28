#include <beyond_the_stars/navigation/surface/surface_route_builder.h>
#include <beyond_the_stars/navigation/surface/surface_route_cost.h>
#include <beyond_the_stars/navigation/surface/surface_route_materialization.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/path_point_geometry.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>

#include <cstddef>
#include <span>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/navigation/surface/surface_graph.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars::surface_detail {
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
} // namespace beyond_the_stars::surface_detail
