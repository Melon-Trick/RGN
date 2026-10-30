#pragma once

#include <rgn/planning/core/query_options.h>

namespace rgn::pathfinding_detail {

struct PreparedPathQuery;

[[nodiscard]] float estimateCost(Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept;
[[nodiscard]] float estimateCost(const PreparedPathQuery& query, Int3 from, Int3 to) noexcept;
[[nodiscard]] float transitionCost(const PreparedPathQuery& query, Int3 from, Int3 to) noexcept;

} // namespace rgn::pathfinding_detail
