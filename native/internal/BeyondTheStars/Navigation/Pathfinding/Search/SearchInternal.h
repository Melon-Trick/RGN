#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>
#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathSmoothing.h>
#include <BeyondTheStars/Navigation/Raycasting/NavigationRaycaster.h>

#include <limits>
#include <optional>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace beyond_the_stars::pathfinding_detail {

struct HierarchyCorridor {
    std::unordered_set<Int3, Int3Hash> cells;
    std::uint32_t scale{1};
    LayerIndex layer{NodeAddress::invalidLayer};
    std::size_t expandedNodes{};

    [[nodiscard]] bool active() const noexcept {
        return scale > 1 && layer != NodeAddress::invalidLayer && !cells.empty();
    }
};

struct SearchRequest {
    const Volume& volume;
    Vec3 requestedStart;
    Vec3 requestedGoal;
    const QueryOptions& options;
    Int3 start;
    Int3 goal;
    std::uint64_t revision;
    const HierarchyCorridor* corridor{};
};

struct Record {
    float g{std::numeric_limits<float>::infinity()};
    Int3 parent{};
    bool hasParent{};
    bool closed{};
};

struct QueueEntry {
    float f{};
    float g{};
    Int3 coordinate{};
};

struct QueueOrder {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept;
};

using Records = std::unordered_map<Int3, Record, Int3Hash>;
using OpenSet = std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueOrder>;

struct SearchState {
    Records records;
    OpenSet open;
    Int3 best{};
    float bestHeuristic{std::numeric_limits<float>::infinity()};
    std::size_t expanded{};
    std::size_t lineOfSightChecks{};
    bool reached{};
};

[[nodiscard]] bool validQuery(Vec3 start, Vec3 goal, const QueryOptions& options) noexcept;
[[nodiscard]] std::optional<PathResult> interrupted(
    const QueryOptions& options);
[[nodiscard]] float heuristicCost(Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept;
[[nodiscard]] float heuristicCost(const SearchRequest& request, Int3 from, Int3 to) noexcept;
[[nodiscard]] float traversalCost(const SearchRequest& request, Int3 from, Int3 to) noexcept;
[[nodiscard]] HierarchyCorridor buildHierarchyCorridor(
    const Volume& volume, Int3 start, Int3 goal, const QueryOptions& options);
[[nodiscard]] bool withinHierarchyCorridor(
    const SearchRequest& request, Int3 coordinate) noexcept;
[[nodiscard]] SearchState initialize(const SearchRequest& request);
[[nodiscard]] bool popNext(SearchState& state, QueueEntry& entry, Record*& record);
void closeAndTrack(const SearchRequest& request, SearchState& state, const QueueEntry& entry,
                   Record& record);
[[nodiscard]] bool diagonalStepVisible(const SearchRequest& request, SearchState& state,
                                       Int3 from, Int3 to);
void enqueue(const SearchRequest& request, SearchState& state, Int3 coordinate,
             float cost, Int3 parent);
[[nodiscard]] PathResult trivialPath(const SearchRequest& request);
[[nodiscard]] PathResult finalize(const SearchRequest& request, SearchState&& state);

[[nodiscard]] PathResult runAStar(const SearchRequest& request);
[[nodiscard]] PathResult runThetaStar(const SearchRequest& request);
[[nodiscard]] PathResult runLazyThetaStar(const SearchRequest& request);
[[nodiscard]] PathResult runKinematicAStar(const SearchRequest& request);

} // namespace beyond_the_stars::pathfinding_detail
