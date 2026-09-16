#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/planning/search/search_strategy.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult executeSearch(const PreparedPathQuery& query, SearchAlgorithm algorithm) {
    switch (algorithm) {
        case SearchAlgorithm::dijkstra: {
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
        case SearchAlgorithm::aStar:
            return runAStar(query);
        case SearchAlgorithm::thetaStar:
            return runThetaStar(query);
        case SearchAlgorithm::lazyThetaStar:
            return runLazyThetaStar(query);
        case SearchAlgorithm::kinematicAStar:
            return runKinematicAStar(query);
    }
    return {PathStatus::invalidRequest, {}, "unknown search algorithm"};
}

} // namespace beyond_the_stars::pathfinding_detail
