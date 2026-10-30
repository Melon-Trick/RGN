#pragma once

#include <rgn/planning/search/search_context.h>

namespace rgn::pathfinding_detail {

[[nodiscard]] PathResult buildTrivialPath(const PreparedPathQuery& query);
[[nodiscard]] PathResult buildSearchResult(const PreparedPathQuery& query, SearchContext&& context);

} // namespace rgn::pathfinding_detail
