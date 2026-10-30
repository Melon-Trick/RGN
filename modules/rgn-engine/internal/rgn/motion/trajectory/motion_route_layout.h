#pragma once

#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_domain_route.h>

#include <cstddef>
#include <optional>
#include <vector>

namespace rgn::motion_detail {

/// Ordered inclusive surface ranges either share one point or expose one connector chord.
/// This is only an index contract: the latter requires an independent union certificate.
/// Subtraction after ordering avoids overflow at the maximum representable path index.
[[nodiscard]] constexpr bool orderedSurfaceBoundary(std::size_t previousEnd,
                                                     std::size_t nextFirst) noexcept {
    return previousEnd == nextFirst || (nextFirst > previousEnd && nextFirst - previousEnd == 1);
}

struct ExecutionSpan {
    DomainSegment range;
    std::optional<NavigationCorridorView> corridor;
    std::optional<TransitionTraversal> departure;
};

/// Resolves selected link occurrences into continuous cell views without geometry copies.
/// No link is inferred from distance. Missing, mismatched or reordered evidence rejects the layout.
/// Multiple Ground snapshots have ordered endpoint indices; adjacent indices expose a connector
/// that must be certified against their union before publication, without independent-leaf fallback.
/// Shared-point seams are action-free departures. References remain scoped to their source.
/// O(cells + links + snapshots) work and
/// O(links + snapshots) output storage; immutable geometry is shared, never flattened or copied.
[[nodiscard]] std::optional<std::vector<ExecutionSpan>>
providerExecutionSpans(const Path& localPath, const DomainSegment& original);

} // namespace rgn::motion_detail
