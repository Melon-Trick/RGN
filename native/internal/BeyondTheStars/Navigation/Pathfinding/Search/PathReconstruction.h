#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchContext.h>

namespace beyond_the_stars::pathfinding_detail {

[[nodiscard]] PathResult buildTrivialPath(
    const PreparedPathQuery& query);
[[nodiscard]] PathResult buildSearchResult(
    const PreparedPathQuery& query, SearchContext&& context);

} // namespace beyond_the_stars::pathfinding_detail
