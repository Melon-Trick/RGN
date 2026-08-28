#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchStrategy.h>

#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchInternal.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult executeSearch(
    const SearchRequest& request, SearchAlgorithm algorithm) {
    switch (algorithm) {
    case SearchAlgorithm::aStar:
        return runAStar(request);
    case SearchAlgorithm::thetaStar:
        return runThetaStar(request);
    case SearchAlgorithm::lazyThetaStar:
        return runLazyThetaStar(request);
    case SearchAlgorithm::kinematicAStar:
        return runKinematicAStar(request);
    }
    return {PathStatus::invalidRequest, {}, "unknown search algorithm"};
}

} // namespace beyond_the_stars::pathfinding_detail
