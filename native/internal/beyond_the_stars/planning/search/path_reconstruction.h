#pragma once

#include <beyond_the_stars/planning/search/search_context.h>

namespace beyond_the_stars::pathfinding_detail {

[[nodiscard]] PathResult buildTrivialPath(const PreparedPathQuery& query);
[[nodiscard]] PathResult buildSearchResult(const PreparedPathQuery& query, SearchContext&& context);

} // namespace beyond_the_stars::pathfinding_detail
