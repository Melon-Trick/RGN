#pragma once
#include <beyond_the_stars/planning/core/query_capabilities.h>
namespace beyond_the_stars::navigation_detail {
[[nodiscard]] constexpr QueryCapabilities surfaceQueryCapabilities() noexcept {
    const auto supported = queryFeatures({QueryFeature::genericPolicy,
                                          QueryFeature::retainedFineRouting,
                                          QueryFeature::heuristicWeight,
                                          QueryFeature::expansionBudget,
                                          QueryFeature::fixedTraversalCost,
                                          QueryFeature::slopeCost,
                                          QueryFeature::corridorCapture,
                                          QueryFeature::cancellation,
                                          QueryFeature::trajectorySpeed,
                                          QueryFeature::deadline});
    const auto adapted = queryFeatures({QueryFeature::heuristic, QueryFeature::scratchAdmission});
    return {queryAlgorithms({SearchAlgorithm::aStar, SearchAlgorithm::dijkstra}),
            queryAlgorithms({SearchAlgorithm::thetaStar, SearchAlgorithm::lazyThetaStar}),
            supported,
            adapted,
            allQueryFeatures & ~(supported | adapted)};
}
} // namespace beyond_the_stars::navigation_detail
