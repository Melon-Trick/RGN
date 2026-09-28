#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_route_cost.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>

#include <cmath>
#include <limits>

#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/navigation/surface/surface_graph.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"

namespace beyond_the_stars::surface_detail {
float surfaceTraversalCost(const SurfaceGraph& graph,
                           const SurfacePatch& from,
                           const SurfacePatch& to,
                           const QueryOptions& options,
                           float base) {
    return base + graph.settings.normalChangeCost * surfaceNormalAngle(from.normal, to.normal)
           + options.traversal.fixedTraversalCost
           + options.traversal.slopeWeight * std::abs(from.center.z - to.center.z);
}
QueryPolicyContext
surfaceEdgeContext(const SurfaceGraph& graph, const SurfacePatch& from, const SurfacePatch& to) {
    return {navigation_domains::surface,
            graph.source,
            graph.revision,
            0,
            0,
            from.center,
            to.center,
            from.id,
            to.id};
}
float surfaceEdgeCost(const SurfaceGraph& graph,
                      const SurfacePatch& from,
                      const SurfacePatch& to,
                      const QueryOptions& options,
                      query_detail::QueryPolicyInvocation* policy) {
    auto value = surfaceTraversalCost(graph, from, to, options, distance(from.center, to.center));
    if (policy) {
        const auto context = surfaceEdgeContext(graph, from, to);
        if (!policy->allows(context))
            return std::numeric_limits<float>::infinity();
        value = policy->evaluate(context, QueryPolicyOperation::traversalCost, value);
    }
    return value;
}
} // namespace beyond_the_stars::surface_detail
