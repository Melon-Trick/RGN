#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/search/search_strategy.h>

#include <array>
#include <cstddef>
#include <utility>
namespace rgn::pathfinding_detail {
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
} // namespace rgn::pathfinding_detail
