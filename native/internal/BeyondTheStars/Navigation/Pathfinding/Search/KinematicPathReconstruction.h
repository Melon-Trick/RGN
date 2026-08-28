#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Search/KinematicSearchContext.h>

namespace beyond_the_stars::pathfinding_detail {

[[nodiscard]] PathResult buildKinematicSearchResult(
    const PreparedPathQuery& query, KinematicSearchContext&& context);

} // namespace beyond_the_stars::pathfinding_detail
