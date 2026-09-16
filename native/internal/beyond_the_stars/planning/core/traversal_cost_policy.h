#pragma once

#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace beyond_the_stars::pathfinding_detail {

[[nodiscard]] inline float calculateTraversalBaseCost(const Volume& volume,
                                                      const QueryOptions& options,
                                                      Int3 from,
                                                      Int3 to) noexcept {
    float result{};
    if (options.policies.traversalCostCalculator) {
        result = options.policies.traversalCostCalculator->cost(volume, from, to);
    } else if (options.traversal.fixedTraversalCost > 0.0F) {
        result = options.traversal.fixedTraversalCost;
    } else {
        result = distance(volume.voxelCenter(from), volume.voxelCenter(to));
    }
    if (!std::isfinite(result) || result < 0.0F)
        return std::numeric_limits<float>::infinity();
    result += options.traversal.slopeWeight
              * std::abs(volume.voxelCenter(to).z - volume.voxelCenter(from).z);

    if (options.policies.queryFilter) {
        const float multiplier = options.policies.queryFilter->costMultiplier(volume, from, to);
        if (!std::isfinite(multiplier) || multiplier < 1.0F)
            return std::numeric_limits<float>::infinity();
        result *= multiplier;
    }
    return result;
}

[[nodiscard]] inline float applyTraversalClearanceCost(float baseCost,
                                                       float availableClearance,
                                                       const QueryOptions& options) noexcept {
    if (!std::isfinite(baseCost) || options.traversal.clearanceWeight <= 0.0F
        || options.traversal.preferredClearance <= 0.0F)
        return baseCost;
    const float deficit = std::clamp((options.traversal.preferredClearance - availableClearance)
                                         / options.traversal.preferredClearance,
                                     0.0F,
                                     1.0F);
    return baseCost * (1.0F + options.traversal.clearanceWeight * deficit);
}

[[nodiscard]] inline float calculateTraversalCost(const Volume& volume,
                                                  const QueryOptions& options,
                                                  Int3 from,
                                                  Int3 to) noexcept {
    const float baseCost = calculateTraversalBaseCost(volume, options, from, to);
    if (!std::isfinite(baseCost) || options.traversal.clearanceWeight <= 0.0F
        || options.traversal.preferredClearance <= 0.0F)
        return baseCost;

    const Vec3 start = volume.voxelCenter(from);
    const Vec3 end = volume.voxelCenter(to);
    const float segmentLength = distance(start, end);
    const auto sampleCount = std::max<std::size_t>(
        1, static_cast<std::size_t>(std::ceil(segmentLength / volume.voxelSize())));
    float maximumDeficit{};
    for (std::size_t sample = 1; sample <= sampleCount; ++sample) {
        const float alpha = static_cast<float>(sample) / static_cast<float>(sampleCount);
        const auto coordinate = volume.worldToVoxel(start + (end - start) * alpha);
        if (!coordinate)
            return std::numeric_limits<float>::infinity();
        const float available = volume.clearance(*coordinate, options.traversal.preferredClearance);
        maximumDeficit = std::max(maximumDeficit,
                                  std::clamp((options.traversal.preferredClearance - available)
                                                 / options.traversal.preferredClearance,
                                             0.0F,
                                             1.0F));
    }
    return baseCost * (1.0F + options.traversal.clearanceWeight * maximumDeficit);
}

[[nodiscard]] inline float calculateEndpointTraversalCost(const Volume& volume,
                                                          const QueryOptions& options,
                                                          Int3 from,
                                                          Int3 to) noexcept {
    const float baseCost = calculateTraversalBaseCost(volume, options, from, to);
    if (!std::isfinite(baseCost) || options.traversal.clearanceWeight <= 0.0F
        || options.traversal.preferredClearance <= 0.0F)
        return baseCost;
    return applyTraversalClearanceCost(
        baseCost, volume.clearance(to, options.traversal.preferredClearance), options);
}

} // namespace beyond_the_stars::pathfinding_detail
