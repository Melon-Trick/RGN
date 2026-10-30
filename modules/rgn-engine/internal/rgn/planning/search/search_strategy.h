#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>

namespace rgn::pathfinding_detail {

struct PreparedPathQuery;

[[nodiscard]] PathResult executeSearch(const PreparedPathQuery& query, SearchAlgorithm algorithm);

[[nodiscard]] PathResult runDijkstra(const PreparedPathQuery& query);
[[nodiscard]] PathResult runAStar(const PreparedPathQuery& query);
[[nodiscard]] PathResult runThetaStar(const PreparedPathQuery& query);
[[nodiscard]] PathResult runLazyThetaStar(const PreparedPathQuery& query);
[[nodiscard]] PathResult runKinematicAStar(const PreparedPathQuery& query);

} // namespace rgn::pathfinding_detail
