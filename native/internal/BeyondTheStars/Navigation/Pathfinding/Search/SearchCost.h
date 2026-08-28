#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

namespace beyond_the_stars::pathfinding_detail {

struct PreparedPathQuery;

[[nodiscard]] float estimateCost(
    Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept;
[[nodiscard]] float estimateCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept;
[[nodiscard]] float transitionCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept;

} // namespace beyond_the_stars::pathfinding_detail
