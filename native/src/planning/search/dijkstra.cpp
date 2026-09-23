#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/planning/search/search_strategy.h>

#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
namespace beyond_the_stars::pathfinding_detail {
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
} // namespace beyond_the_stars::pathfinding_detail
