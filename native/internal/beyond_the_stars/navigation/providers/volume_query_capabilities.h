#pragma once
#include <beyond_the_stars/planning/core/query_capabilities.h>
namespace beyond_the_stars::navigation_detail {
[[nodiscard]] constexpr QueryCapabilities volumeQueryCapabilities() noexcept {
    const auto adapted = queryFeatures({QueryFeature::actionCost, QueryFeature::scratchAdmission});
    return {queryAlgorithms({SearchAlgorithm::aStar,
                             SearchAlgorithm::thetaStar,
                             SearchAlgorithm::lazyThetaStar,
                             SearchAlgorithm::kinematicAStar,
                             SearchAlgorithm::dijkstra}),
            0,
            allQueryFeatures & ~adapted,
            adapted,
            0};
}
} // namespace beyond_the_stars::navigation_detail
