#pragma once

#include <rgn/navigation/surface/surface_graph.h>

namespace rgn::foundation_detail {
class BudgetMemoryResource;
}
namespace rgn::query_detail {
class QueryPolicyInvocation;
}

namespace rgn::surface_detail {

class SurfacePathfinder final {
public:
    [[nodiscard]] static PathResult find(const SurfaceGraph& graph,
                                         Vec3 start,
                                         Vec3 goal,
                                         const QueryOptions& options,
                                         foundation_detail::BudgetMemoryResource* memory,
                                         query_detail::QueryPolicyInvocation* policy = nullptr);
};

} // namespace rgn::surface_detail
