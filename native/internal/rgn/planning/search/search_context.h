#pragma once

#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_frontier_order.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <queue>
#include <span>

namespace rgn::pathfinding_detail {

struct SearchNodeRecord {
    float pathCost{std::numeric_limits<float>::infinity()};
    Int3 parent{};
    bool hasParent{};
    bool closed{};
};

struct PendingSearchNode {
    float estimatedTotalCost{};
    float pathCost{};
    Int3 coordinate{};
};

using PendingSearchNodeOrder = SearchFrontierOrder<PendingSearchNode>;

using SearchNodeRecords = foundation_detail::BudgetMap<Int3, SearchNodeRecord, Int3Hash>;
using SearchFrontier = std::priority_queue<PendingSearchNode,
                                           foundation_detail::BudgetVector<PendingSearchNode>,
                                           PendingSearchNodeOrder>;

struct SearchContext {
    explicit SearchContext(foundation_detail::BudgetMemoryResource* scratch)
        : records(scratch), frontier(PendingSearchNodeOrder{},
                                     foundation_detail::BudgetVector<PendingSearchNode>(scratch)) {}

    SearchNodeRecords records;
    SearchFrontier frontier;
    Int3 bestCoordinate{};
    float bestEstimatedCost{std::numeric_limits<float>::infinity()};
    std::size_t expandedNodes{};
    std::size_t lineOfSightChecks{};
    bool reachedGoal{};
};

/// Geometric support of one expansion, derived from freeNeighbours at the same
/// radius/connectivity/revision. No policy verdict is cached. Consumers must reject
/// a changed world before publishing their result; this value never survives an expansion.
class GridNeighbourSupport final {
public:
    GridNeighbourSupport(Int3 origin, std::span<const Int3> neighbours) noexcept {
        for (const auto neighbour : neighbours)
            mask_ |= bit(neighbour - origin);
    }
    [[nodiscard]] bool containsOffset(Int3 offset) const noexcept {
        return (mask_ & bit(offset)) != 0;
    }

private:
    [[nodiscard]] static std::uint32_t bit(Int3 offset) noexcept {
        if (offset.x < -1 || offset.x > 1 || offset.y < -1 || offset.y > 1 || offset.z < -1
            || offset.z > 1 || offset == Int3{})
            return 0;
        const auto index =
            static_cast<unsigned>((offset.x + 1) + 3 * (offset.y + 1) + 9 * (offset.z + 1));
        return std::uint32_t{1} << index;
    }
    std::uint32_t mask_{};
};

[[nodiscard]] SearchContext makeSearchContext(const PreparedPathQuery& query);
[[nodiscard]] bool
takeNextNode(SearchContext& context, PendingSearchNode& pending, SearchNodeRecord*& record);
void closeSearchNode(const PreparedPathQuery& query,
                     SearchContext& context,
                     const PendingSearchNode& pending,
                     SearchNodeRecord& record);
[[nodiscard]] bool
diagonalTransitionAllowed(const PreparedPathQuery& query,
                          SearchContext& context,
                          Int3 from,
                          Int3 to,
                          std::optional<GridNeighbourSupport> support = std::nullopt);
void relaxSearchNode(const PreparedPathQuery& query,
                     SearchContext& context,
                     Int3 coordinate,
                     float pathCost,
                     Int3 parent);

} // namespace rgn::pathfinding_detail
