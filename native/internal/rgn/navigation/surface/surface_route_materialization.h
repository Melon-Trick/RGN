#pragma once
#include <rgn/navigation/surface/surface_graph.h>

#include <span>

namespace rgn::foundation_detail {
class BudgetMemoryResource;
}
namespace rgn::query_detail {
class QueryPolicyInvocation;
}
namespace rgn::surface_detail {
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
