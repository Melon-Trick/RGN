#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/search_strategy.h>

#include <array>
#include <cstddef>
#include <utility>
namespace beyond_the_stars::pathfinding_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable algorithms{
    std::array{std::pair{SearchAlgorithm::aStar, &runAStar},
               std::pair{SearchAlgorithm::thetaStar, &runThetaStar},
               std::pair{SearchAlgorithm::lazyThetaStar, &runLazyThetaStar},
               std::pair{SearchAlgorithm::kinematicAStar, &runKinematicAStar},
               std::pair{SearchAlgorithm::dijkstra, &runDijkstra}}};
} // namespace
PathResult executeSearch(const PreparedPathQuery& query, SearchAlgorithm algorithm) {
    const auto* selected = algorithms.find(algorithm);
    if (!selected)
        return {PathStatus::invalidRequest, {}, "unknown search algorithm"};
    return (*selected)(query);
}
} // namespace beyond_the_stars::pathfinding_detail
