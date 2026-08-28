#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchCost.h>

#include <BeyondTheStars/Navigation/Volume/Volume.h>

#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/PathQuery.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace beyond_the_stars::pathfinding_detail {

float estimateCost(
    Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize *
           (heuristic == Heuristic::manhattan
                ? x + y + z
                : std::sqrt(x * x + y * y + z * z));
}

float estimateCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept {
    if (query.options.policies.heuristicCalculator) {
        const float value = query.options.policies.heuristicCalculator->estimate(
            from, to, query.volume.voxelSize());
        return std::isfinite(value) && value >= 0.0F
                   ? value
                   : std::numeric_limits<float>::infinity();
    }
    return estimateCost(
        from, to, query.options.search.heuristic, query.volume.voxelSize());
}

float transitionCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept {
    float result{};
    if (query.options.policies.traversalCostCalculator) {
        const float value = query.options.policies.traversalCostCalculator->cost(
            query.volume, from, to);
        result = std::isfinite(value) && value >= 0.0F
                     ? value
                     : std::numeric_limits<float>::infinity();
    } else if (query.options.traversal.fixedTraversalCost > 0.0F) {
        result = query.options.traversal.fixedTraversalCost;
    } else {
        result = estimateCost(
            from, to, Heuristic::euclidean,
            query.volume.voxelSize());
    }

    if (query.options.policies.queryFilter) {
        const float multiplier = query.options.policies.queryFilter->costMultiplier(
            query.volume, from, to);
        if (!std::isfinite(multiplier) || multiplier < 1.0F)
            return std::numeric_limits<float>::infinity();
        result *= multiplier;
    }
    if (!std::isfinite(result) ||
        query.options.traversal.clearanceWeight <= 0.0F ||
        query.options.traversal.preferredClearance <= 0.0F)
        return result;

    const Vec3 start = query.volume.voxelCenter(from);
    const Vec3 end = query.volume.voxelCenter(to);
    const float segmentLength = distance(start, end);
    const auto sampleCount = std::max<std::size_t>(
        1, static_cast<std::size_t>(
               std::ceil(segmentLength / query.volume.voxelSize())));
    float maximumDeficit{};
    for (std::size_t sample = 1; sample <= sampleCount; ++sample) {
        const float alpha = static_cast<float>(sample) /
                            static_cast<float>(sampleCount);
        const auto coordinate = query.volume.worldToVoxel(
            start + (end - start) * alpha);
        if (!coordinate)
            return std::numeric_limits<float>::infinity();
        const float available = query.volume.clearance(
            *coordinate, query.options.traversal.preferredClearance);
        maximumDeficit = std::max(
            maximumDeficit,
            std::clamp(
                (query.options.traversal.preferredClearance - available) /
                    query.options.traversal.preferredClearance,
                0.0F, 1.0F));
    }
    return result *
           (1.0F + query.options.traversal.clearanceWeight * maximumDeficit);
}

} // namespace beyond_the_stars::pathfinding_detail
