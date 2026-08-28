#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

namespace beyond_the_stars::pathfinding_detail {

struct PreparedPathQuery;

[[nodiscard]] PathResult executeSearch(
    const PreparedPathQuery& query, SearchAlgorithm algorithm);

[[nodiscard]] PathResult runAStar(const PreparedPathQuery& query);
[[nodiscard]] PathResult runThetaStar(const PreparedPathQuery& query);
[[nodiscard]] PathResult runLazyThetaStar(const PreparedPathQuery& query);
[[nodiscard]] PathResult runKinematicAStar(const PreparedPathQuery& query);

} // namespace beyond_the_stars::pathfinding_detail
