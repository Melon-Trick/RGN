#pragma once

#include <rgn/planning/search/kinematic_search_context.h>

namespace rgn::pathfinding_detail {

[[nodiscard]] PathResult buildKinematicSearchResult(const PreparedPathQuery& query,
                                                    KinematicSearchContext&& context);

} // namespace rgn::pathfinding_detail
