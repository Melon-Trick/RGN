#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/traversal_cost_policy.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h> // IWYU pragma: keep
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/planning/search/search_cost.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <limits>

namespace beyond_the_stars::pathfinding_detail {

float estimateCost(Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize
           * (heuristic == Heuristic::manhattan ? x + y + z : std::sqrt(x * x + y * y + z * z));
}

float estimateCost(const PreparedPathQuery& query, Int3 from, Int3 to) noexcept {
    if (query.options.search.algorithm != SearchAlgorithm::dijkstra
        && query.options.policies.heuristicCalculator) {
        const float value = query.options.policies.heuristicCalculator->estimate(
            from, to, query.volume.voxelSize());
        return std::isfinite(value) && value >= 0.0F ? value
                                                     : std::numeric_limits<float>::infinity();
    }
    return estimateCost(from, to, query.options.search.heuristic, query.volume.voxelSize());
}

float transitionCost(const PreparedPathQuery& query, Int3 from, Int3 to) noexcept {
    return calculateTraversalCost(query.volume, query.options, from, to);
}

} // namespace beyond_the_stars::pathfinding_detail
