#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

#include <optional>
#include <unordered_set>

namespace beyond_the_stars::pathfinding_detail {

struct HierarchyCorridor {
    std::unordered_set<Int3, Int3Hash> cells;
    std::uint32_t scale{1};
    LayerIndex layer{NodeAddress::invalidLayer};
    std::size_t expandedNodes{};

    [[nodiscard]] bool active() const noexcept {
        return scale > 1 && layer != NodeAddress::invalidLayer &&
               !cells.empty();
    }
};

struct PreparedPathQuery {
    const Volume& volume;
    Vec3 requestedStart;
    Vec3 requestedGoal;
    const QueryOptions& options;
    Int3 start;
    Int3 goal;
    std::uint64_t revision;
    const HierarchyCorridor* corridor{};
};

[[nodiscard]] bool validPathQuery(
    Vec3 start, Vec3 goal, const QueryOptions& options) noexcept;
[[nodiscard]] std::optional<PathResult> queryInterruption(
    const QueryOptions& options);
[[nodiscard]] HierarchyCorridor buildHierarchyCorridor(
    const Volume& volume, Int3 start, Int3 goal,
    const QueryOptions& options);
[[nodiscard]] bool withinHierarchyCorridor(
    const PreparedPathQuery& query, Int3 coordinate) noexcept;
[[nodiscard]] float estimateCost(
    Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept;
[[nodiscard]] float estimateCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept;
[[nodiscard]] float transitionCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept;

} // namespace beyond_the_stars::pathfinding_detail
