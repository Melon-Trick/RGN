#pragma once
#include <beyond_the_stars/planning/core/query_capabilities.h>
namespace beyond_the_stars::navigation_detail {
[[nodiscard]] constexpr QueryCapabilities groundQueryCapabilities() noexcept {
    const auto supported = queryFeatures({QueryFeature::genericPolicy,
                                          QueryFeature::expansionBudget,
                                          QueryFeature::partialPath,
                                          QueryFeature::clearancePreference,
                                          QueryFeature::fixedTraversalCost,
                                          QueryFeature::slopeCost,
                                          QueryFeature::actionCost,
                                          QueryFeature::corridorSampling,
                                          QueryFeature::corridorCapture,
                                          QueryFeature::trajectorySpeed,
                                          QueryFeature::cancellation,
                                          QueryFeature::deadline,
                                          QueryFeature::retainedFineRouting});
    const auto adapted = queryFeatures({QueryFeature::heuristic, QueryFeature::agentRadius});
    return {queryAlgorithms({SearchAlgorithm::aStar, SearchAlgorithm::dijkstra}),
            queryAlgorithms({SearchAlgorithm::thetaStar, SearchAlgorithm::lazyThetaStar}),
            supported,
            adapted,
            allQueryFeatures & ~(supported | adapted)};
}
} // namespace beyond_the_stars::navigation_detail
