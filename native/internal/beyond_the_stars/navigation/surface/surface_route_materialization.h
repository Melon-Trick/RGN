#pragma once
#include <beyond_the_stars/navigation/surface/surface_graph.h>

#include <span>

namespace beyond_the_stars::foundation_detail {
class BudgetMemoryResource;
}
namespace beyond_the_stars::query_detail {
class QueryPolicyInvocation;
}
namespace beyond_the_stars::surface_detail {
[[nodiscard]] PathResult materializeSurfaceRoute(const SurfaceGraph& graph,
                                                 std::span<const std::size_t> chain,
                                                 Vec3 start,
                                                 Vec3 goal,
                                                 const QueryOptions& options,
                                                 foundation_detail::BudgetMemoryResource* memory,
                                                 std::size_t expanded,
                                                 float selectedCost,
                                                 query_detail::QueryPolicyInvocation* policy);
}
