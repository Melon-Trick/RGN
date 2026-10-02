#pragma once
#include <rgn/planning/core/query_capabilities.h>
namespace rgn::navigation_detail {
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
} // namespace rgn::navigation_detail
