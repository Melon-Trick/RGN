#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

namespace beyond_the_stars::pathfinding_detail {

struct PreparedPathQuery;

struct HierarchyCorridor {
    HierarchyCorridor() = default;
    explicit HierarchyCorridor(foundation_detail::BudgetMemoryResource* scratch) : cells(scratch) {}

    foundation_detail::BudgetSet<Int3, Int3Hash> cells;
    std::uint32_t scale{1};
    LayerIndex layer{NodeAddress::invalidLayer};
    std::size_t expandedNodes{};

    [[nodiscard]] bool active() const noexcept {
        return scale > 1 && layer != NodeAddress::invalidLayer && !cells.empty();
    }
};

[[nodiscard]] HierarchyCorridor
buildHierarchyCorridor(const Volume& volume,
                       Int3 start,
                       Int3 goal,
                       const QueryOptions& options,
                       foundation_detail::BudgetMemoryResource* scratch);
[[nodiscard]] bool withinHierarchyCorridor(const PreparedPathQuery& query,
                                           Int3 coordinate) noexcept;

} // namespace beyond_the_stars::pathfinding_detail
