#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_corridor.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_domain_route.h>

#include <optional>
#include <vector>

namespace beyond_the_stars::motion_detail {

struct ExecutionSpan {
    DomainSegment range;
    std::optional<NavigationCorridorView> corridor;
    std::optional<TransitionTraversal> departure;
};

/// Resolves selected link occurrences into continuous cell views without geometry copies.
/// No link is inferred from distance. Missing, mismatched or reordered evidence rejects the layout.
/// Multiple Ground snapshots must share ordered endpoint indices; their seams are action-free
/// departures. References remain scoped to their source. O(cells + links + snapshots) work and
/// O(links + snapshots) output storage; immutable geometry is shared, never flattened or copied.
[[nodiscard]] std::optional<std::vector<ExecutionSpan>>
providerExecutionSpans(const Path& localPath, DomainSegment original);

} // namespace beyond_the_stars::motion_detail
