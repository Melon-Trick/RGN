#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

namespace beyond_the_stars::pathfinding_detail {

struct SearchRequest;

[[nodiscard]] PathResult executeSearch(
    const SearchRequest& request, SearchAlgorithm algorithm);

} // namespace beyond_the_stars::pathfinding_detail
