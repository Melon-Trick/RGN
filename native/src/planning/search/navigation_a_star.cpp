#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/search/grid_search_runner.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_context.h>
#include <rgn/planning/search/search_cost.h>
#include <rgn/planning/search/search_strategy.h>

namespace rgn::pathfinding_detail {

PathResult runAStar(const PreparedPathQuery& query) {
    return runGridSearch(
        query,
        "A*",
        [](SearchContext&, const PendingSearchNode&, SearchNodeRecord&) { return true; },
        [&](SearchContext& context,
            const PendingSearchNode& pending,
            const SearchNodeRecord& current,
            Int3 neighbour) {
            const float cost =
                current.pathCost + transitionCost(query, pending.coordinate, neighbour);
            relaxSearchNode(query, context, neighbour, cost, pending.coordinate);
        });
}

} // namespace rgn::pathfinding_detail
