#include <rgn/navigation/ground/ground_route_cost.h>
#include <rgn/planning/core/navigation_query_policy.h>

#include <algorithm>
#include <cmath>
#include <ground_query_mesh.h>
#include <ground_query_status.h>
#include <limits>
namespace rgn {
float RouteCostContext::cost(const void* data,
                             const float* from,
                             const float* to,
                             rgnGroundQueryPolyRef reference,
                             const rgnGroundQueryPoly* polygon,
                             float base) {
    auto& context = *static_cast<const RouteCostContext*>(data);
    float value = base + context.policy.fixedTraversalCost
                  + context.policy.slopeWeight * std::abs(to[1] - from[1]);
    if (polygon->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
        value += context.policy.actionWeight;
    if (context.host) {
        auto request = context.context;
        request.from = {from[0], from[2], from[1]};
        request.to = {to[0], to[2], to[1]};
        request.fromReference = reference;
        if (!context.host->allows(request)) {
            context.rejectedSegment = true;
            return std::numeric_limits<float>::infinity();
        }
        value = context.host->evaluate(request, QueryPolicyOperation::traversalCost, value);
    }
    if (polygon->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
        return value;
    if (context.policy.clearanceWeight > 0
        && context.policy.preferredClearance > context.bakedRadius) {
        const float middle[3]{
            (from[0] + to[0]) * .5F, (from[1] + to[1]) * .5F, (from[2] + to[2]) * .5F};
        const float horizon =
            std::max(0.F, context.policy.preferredClearance - context.bakedRadius);
        float available = horizon, position[3]{}, normal[3]{};
        const auto status = context.clearance.findDistanceToWall(
            reference, middle, horizon, &context.wallFilter, &available, position, normal);
        if (rgnGroundQueryStatusFailed(status) || (status & RGN_GROUND_QUERY_OUT_OF_NODES) != 0)
            available = 0;
        const float deficit = std::clamp(
            1.F - (available + context.bakedRadius) / context.policy.preferredClearance, 0.F, 1.F);
        value *= 1.F + context.policy.clearanceWeight * deficit;
    }
    return value;
}
float RouteCostContext::heuristic(const void* data,
                                  const float* from,
                                  const float* to,
                                  float base) {
    const auto& context = *static_cast<const RouteCostContext*>(data);
    auto request = context.context;
    request.from = {from[0], from[2], from[1]};
    request.to = {to[0], to[2], to[1]};
    return context.host->evaluate(request, QueryPolicyOperation::heuristic, base);
}
} // namespace rgn
