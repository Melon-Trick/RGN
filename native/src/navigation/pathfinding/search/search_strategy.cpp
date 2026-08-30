#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_strategy.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult executeSearch(const PreparedPathQuery& query, SearchAlgorithm algorithm) {
    switch (algorithm) {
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
