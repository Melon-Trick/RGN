#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/planning/search/path_query.h>

#include <limits>
#include <queue>

namespace beyond_the_stars::pathfinding_detail {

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

struct PendingSearchNodeOrder {
    [[nodiscard]] bool operator()(const PendingSearchNode& lhs,
                                  const PendingSearchNode& rhs) const noexcept;
};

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

[[nodiscard]] SearchContext makeSearchContext(const PreparedPathQuery& query);
[[nodiscard]] bool
takeNextNode(SearchContext& context, PendingSearchNode& pending, SearchNodeRecord*& record);
void closeSearchNode(const PreparedPathQuery& query,
                     SearchContext& context,
                     const PendingSearchNode& pending,
                     SearchNodeRecord& record);
[[nodiscard]] bool diagonalTransitionAllowed(const PreparedPathQuery& query,
                                             SearchContext& context,
                                             Int3 from,
                                             Int3 to);
void relaxSearchNode(const PreparedPathQuery& query,
                     SearchContext& context,
                     Int3 coordinate,
                     float pathCost,
                     Int3 parent);

} // namespace beyond_the_stars::pathfinding_detail
