#pragma once

#include <beyond_the_stars/planning/core/query_options.h>

#include <cmath>

namespace beyond_the_stars::post_processing_detail {

// Same cost admissibility for every optimizer; costs include host traversal policy.
[[nodiscard]] inline bool
acceptsOptimizationCost(float candidate, float replaced, const QueryOptions& options) noexcept {
    constexpr float comparisonEpsilon = 1.0e-5F;
    return std::isfinite(candidate) && std::isfinite(replaced)
           && candidate <= replaced * (1.0F + options.postProcessing.postProcessCostTolerance)
                               + comparisonEpsilon;
}

} // namespace beyond_the_stars::post_processing_detail
