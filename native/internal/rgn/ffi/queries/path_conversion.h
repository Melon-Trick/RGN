#pragma once
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <optional>

namespace rgn::ffi_detail {
[[nodiscard]] RgnPathPoint convert(const PathPoint& point) noexcept;
[[nodiscard]] std::optional<SearchAlgorithm>
convertAlgorithm(RgnNavigationSearchAlgorithm algorithm) noexcept;
[[nodiscard]] std::optional<QueryOptions>
convertQuery(const RgnNavigationPathQuery* query) noexcept;
inline void applyTraversalCosts(QueryOptions& options,
                                const RgnNavigationTraversalCosts& costs) noexcept {
    options.traversal.slopeWeight = costs.slope_weight;
    options.traversal.actionWeight = costs.action_weight;
}
[[nodiscard]] float maximumInterVolumeGap(const RgnNavigationPathQuery* query) noexcept;
[[nodiscard]] RgnNavigationStatus pathStatus(const PathResult& result) noexcept;
[[nodiscard]] RgnNavigationStatus createPath(PathResult result,
                                             RgnNavigationPath** outputPath) noexcept;

} // namespace rgn::ffi_detail
