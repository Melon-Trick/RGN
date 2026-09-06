#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/search/grid_search_runner.h>
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/planning/search/search_context.h>
#include <beyond_the_stars/planning/search/search_cost.h>
#include <beyond_the_stars/planning/search/search_strategy.h>

namespace beyond_the_stars::pathfinding_detail {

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

} // namespace beyond_the_stars::pathfinding_detail
