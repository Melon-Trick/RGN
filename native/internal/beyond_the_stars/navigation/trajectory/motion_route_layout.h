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
[[nodiscard]] std::optional<std::vector<ExecutionSpan>>
providerExecutionSpans(const Path& localPath, DomainSegment original);

} // namespace beyond_the_stars::motion_detail
