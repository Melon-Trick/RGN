#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_waypoint_proposals.h>

#include <cstddef>

namespace rgn::query_detail {
/// Borrowed synchronous, nonrecursive native subquery port. The provider owns
/// cumulative expansion accounting, generation guards and original-policy
/// validation; only full success is composable. No dispatch allocation/ownership.
class WaypointSubquery {
public:
    template <class Query>
    explicit WaypointSubquery(Query& query) noexcept
        : state_(&query), invoke_([](const void* state, Vec3 from, Vec3 to) {
              return (*static_cast<const Query*>(state))(from, to);
          }) {}
    [[nodiscard]] PathResult find(Vec3 from, Vec3 to) const {
        return invoke_(state_, from, to);
    }

private:
    const void* state_;
    PathResult (*invoke_)(const void*, Vec3, Vec3);
};
struct WaypointRouteLimits {
    std::size_t maximumPoints, maximumCells;
    const RetainedMemoryBudget* memory;
};
/// Compare the finite proposals by native configured cost, stable on ties.
/// Fixed-world provider-local legs only; no bridges, frame conversions or
/// alternate solver. Returned Path owns normal provider result storage. Extra
/// retained intermediate results and composition buffers are admitted while
/// live, excluding allocator metadata and provider-owned result construction.
/// Refusal publishes no prefix, even after an earlier feasible proposal.
[[nodiscard]] PathResult planWaypointRoute(const QueryWaypointProposals& source,
                                           QueryPolicyContext context,
                                           Vec3 start,
                                           Vec3 goal,
                                           const WaypointSubquery& query,
                                           WaypointRouteLimits limits,
                                           const QueryControl& execution);
} // namespace rgn::query_detail
