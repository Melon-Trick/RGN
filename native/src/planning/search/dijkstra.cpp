#include <rgn/planning/core/query_options.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_strategy.h>

#include "rgn/planning/core/navigation_pathing_types.h"
namespace rgn::pathfinding_detail {
PathResult runDijkstra(const PreparedPathQuery& query) {
    auto policy = query.options;
    policy.search.algorithm = SearchAlgorithm::dijkstra;
    policy.search.heuristicWeight = 0;
    const PreparedPathQuery uniform{query.volume,
                                    query.requestedStart,
                                    query.requestedGoal,
                                    policy,
                                    query.start,
                                    query.goal,
                                    query.revision,
                                    nullptr,
                                    query.scratch};
    return runAStar(uniform);
}
} // namespace rgn::pathfinding_detail
