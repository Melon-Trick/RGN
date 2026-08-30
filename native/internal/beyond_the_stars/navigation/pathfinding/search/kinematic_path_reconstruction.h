#pragma once

#include <beyond_the_stars/navigation/pathfinding/search/kinematic_search_context.h>

namespace beyond_the_stars::pathfinding_detail {

[[nodiscard]] PathResult buildKinematicSearchResult(const PreparedPathQuery& query,
                                                    KinematicSearchContext&& context);

} // namespace beyond_the_stars::pathfinding_detail
