#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <unordered_set>

namespace beyond_the_stars::pathfinding_detail {

struct PreparedPathQuery;

struct HierarchyCorridor {
    std::unordered_set<Int3, Int3Hash> cells;
    std::uint32_t scale{1};
    LayerIndex layer{NodeAddress::invalidLayer};
    std::size_t expandedNodes{};

    [[nodiscard]] bool active() const noexcept {
        return scale > 1 && layer != NodeAddress::invalidLayer && !cells.empty();
    }
};

[[nodiscard]] HierarchyCorridor
buildHierarchyCorridor(const Volume& volume, Int3 start, Int3 goal, const QueryOptions& options);
[[nodiscard]] bool withinHierarchyCorridor(const PreparedPathQuery& query,
                                           Int3 coordinate) noexcept;

} // namespace beyond_the_stars::pathfinding_detail
