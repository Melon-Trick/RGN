#pragma once
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <optional>

namespace beyond_the_stars::ffi_detail {
[[nodiscard]] BtsPathPoint convert(const PathPoint& point) noexcept;
[[nodiscard]] std::optional<SearchAlgorithm>
convertAlgorithm(BtsNavigationSearchAlgorithm algorithm) noexcept;
[[nodiscard]] std::optional<QueryOptions>
convertQuery(const BtsNavigationPathQuery* query) noexcept;
inline void applyTraversalCosts(QueryOptions& options,
                                const BtsNavigationTraversalCosts& costs) noexcept {
    options.traversal.slopeWeight = costs.slope_weight;
    options.traversal.actionWeight = costs.action_weight;
}
[[nodiscard]] float maximumInterVolumeGap(const BtsNavigationPathQuery* query) noexcept;
[[nodiscard]] BtsNavigationStatus pathStatus(const PathResult& result) noexcept;
[[nodiscard]] BtsNavigationStatus createPath(PathResult result,
                                             BtsNavigationPath** outputPath) noexcept;

} // namespace beyond_the_stars::ffi_detail
