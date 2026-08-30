#pragma once

#include <beyond_the_stars/navigation/pathfinding/search/kinematic_state.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>

#include <limits>
#include <queue>
#include <unordered_map>

namespace beyond_the_stars::pathfinding_detail {

struct KinematicSearchNodeRecord {
    float pathCost{std::numeric_limits<float>::infinity()};
    KinematicState parent{};
    bool hasParent{};
    bool closed{};
};

struct PendingKinematicState {
    float estimatedTotalCost{};
    float pathCost{};
    KinematicState state{};
};

struct PendingKinematicStateOrder {
    [[nodiscard]] bool operator()(const PendingKinematicState& lhs,
                                  const PendingKinematicState& rhs) const noexcept;
};

using KinematicSearchNodeRecords =
    std::unordered_map<KinematicState, KinematicSearchNodeRecord, KinematicStateHash>;
using KinematicSearchFrontier = std::priority_queue<PendingKinematicState,
                                                    std::vector<PendingKinematicState>,
                                                    PendingKinematicStateOrder>;

struct KinematicSearchContext {
    KinematicSearchNodeRecords records;
    KinematicSearchFrontier frontier;
    KinematicState start{};
    KinematicState bestState{};
    float bestEstimatedCost{std::numeric_limits<float>::infinity()};
    std::size_t expandedNodes{};
    bool reachedGoal{};
};

[[nodiscard]] KinematicSearchContext makeKinematicSearchContext(const PreparedPathQuery& query);
[[nodiscard]] bool takeNextKinematicState(KinematicSearchContext& context,
                                          PendingKinematicState& pending,
                                          KinematicSearchNodeRecord*& record);
void closeKinematicState(const PreparedPathQuery& query,
                         KinematicSearchContext& context,
                         const PendingKinematicState& pending,
                         KinematicSearchNodeRecord& record);
void relaxKinematicState(const PreparedPathQuery& query,
                         KinematicSearchContext& context,
                         const KinematicState& state,
                         float pathCost,
                         const KinematicState& parent);

} // namespace beyond_the_stars::pathfinding_detail
