#include "Nav3DSearchInternal.h"

#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DPathHeuristicCalculator.h>
#include <BeyondTheStars/Nav3D/Pathfinding/Search/Nav3DPathTraversalCostCalculator.h>

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace beyond_the_stars::pathfinding_detail {

bool QueueOrder::operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept {
    if (lhs.f != rhs.f) return lhs.f > rhs.f;
    return lhs.g < rhs.g;
}

bool validQuery(Vec3 start, Vec3 goal, const QueryOptions& options) noexcept {
    return start.finite() && goal.finite() && options.maximumExpandedNodes > 0 &&
           options.heuristicWeight >= 0.0F && std::isfinite(options.heuristicWeight) &&
           options.agentRadius >= 0.0F && std::isfinite(options.agentRadius) &&
           options.fixedTraversalCost >= 0.0F && std::isfinite(options.fixedTraversalCost) &&
           (options.connectivity == 6 || options.connectivity == 18 || options.connectivity == 26) &&
           (options.heuristic == Heuristic::euclidean || options.heuristic == Heuristic::manhattan);
}

float heuristicCost(Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize * (heuristic == Heuristic::manhattan ? x + y + z
                                                          : std::sqrt(x * x + y * y + z * z));
}

float heuristicCost(const SearchRequest& request, Int3 from, Int3 to) noexcept {
    if (request.options.heuristicCalculator) {
        const float value = request.options.heuristicCalculator->estimate(
            from, to, request.volume.voxelSize());
        return std::isfinite(value) && value >= 0.0F
                   ? value : std::numeric_limits<float>::infinity();
    }
    return heuristicCost(from, to, request.options.heuristic, request.volume.voxelSize());
}

float traversalCost(const SearchRequest& request, Int3 from, Int3 to) noexcept {
    if (request.options.traversalCostCalculator) {
        const float value = request.options.traversalCostCalculator->cost(
            request.volume, from, to);
        return std::isfinite(value) && value >= 0.0F
                   ? value : std::numeric_limits<float>::infinity();
    }
    if (request.options.fixedTraversalCost > 0.0F)
        return request.options.fixedTraversalCost;
    return heuristicCost(from, to, Heuristic::euclidean, request.volume.voxelSize());
}

SearchState initialize(const SearchRequest& request) {
    SearchState state;
    state.best = request.start;
    state.bestHeuristic = heuristicCost(request, request.start, request.goal);
    Record& start = state.records[request.start];
    start.g = 0.0F;
    start.parent = request.start;
    start.hasParent = true;
    state.open.push({state.bestHeuristic * request.options.heuristicWeight, 0.0F, request.start});
    return state;
}

bool popNext(SearchState& state, QueueEntry& entry, Record*& record) {
    while (!state.open.empty()) {
        entry = state.open.top();
        state.open.pop();
        const auto found = state.records.find(entry.coordinate);
        if (found == state.records.end() || found->second.closed ||
            entry.g > found->second.g + 1.0e-5F) continue;
        record = &found->second;
        return true;
    }
    return false;
}

void closeAndTrack(const SearchRequest& request, SearchState& state, const QueueEntry& entry,
                   Record& record) {
    record.closed = true;
    ++state.expanded;
    const float remaining = heuristicCost(request, entry.coordinate, request.goal);
    if (remaining < state.bestHeuristic) {
        state.bestHeuristic = remaining;
        state.best = entry.coordinate;
    }
    if (entry.coordinate == request.goal) {
        state.reached = true;
        state.best = entry.coordinate;
    }
}

bool diagonalStepVisible(const SearchRequest& request, SearchState& state, Int3 from, Int3 to) {
    const Int3 offset = to - from;
    const int changedAxes = (offset.x != 0) + (offset.y != 0) + (offset.z != 0);
    if (changedAxes <= 1) return true;
    ++state.lineOfSightChecks;
    return Raycaster::lineOfSight(request.volume, request.volume.voxelCenter(from),
                                  request.volume.voxelCenter(to), request.options.agentRadius);
}

void enqueue(const SearchRequest& request, SearchState& state, Int3 coordinate,
             float cost, Int3 parent) {
    if (!std::isfinite(cost) || cost < 0.0F) return;
    Record& next = state.records[coordinate];
    if (next.closed || cost + 1.0e-5F >= next.g) return;
    next.g = cost;
    next.parent = parent;
    next.hasParent = true;
    const float h = heuristicCost(request, coordinate, request.goal);
    if (!std::isfinite(h)) return;
    state.open.push({cost + request.options.heuristicWeight * h, cost, coordinate});
}

PathResult trivialPath(const SearchRequest& request) {
    const auto requestedStartVoxel = request.volume.worldToVoxel(request.requestedStart);
    const auto requestedGoalVoxel = request.volume.worldToVoxel(request.requestedGoal);
    const Vec3 safeStart = requestedStartVoxel && *requestedStartVoxel == request.start &&
                                   request.volume.traversable(request.start, request.options.agentRadius)
                               ? request.requestedStart
                               : request.volume.voxelCenter(request.start);
    const Vec3 safeGoal = requestedGoalVoxel && *requestedGoalVoxel == request.goal &&
                                  request.volume.traversable(request.goal, request.options.agentRadius)
                              ? request.requestedGoal
                              : request.volume.voxelCenter(request.goal);
    Path path{{{safeStart, request.volume.id(), request.start},
               {safeGoal, request.volume.id(), request.goal}},
              distance(safeStart, safeGoal), 0, 0, request.revision};
    return {PathStatus::success, std::move(path), {}};
}

PathResult finalize(const SearchRequest& request, SearchState&& state) {
    const bool budgetExceeded = !state.reached && !state.open.empty() &&
                                state.expanded >= request.options.maximumExpandedNodes;
    if (!state.reached && !request.options.allowPartial) {
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath, {},
                budgetExceeded ? "explicit expansion budget exhausted" : "open set exhausted"};
    }
    if (!state.reached && state.best == request.start) {
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath, {},
                "no progress toward goal"};
    }

    std::vector<Int3> reversed;
    std::unordered_set<Int3, Int3Hash> chain;
    Int3 cursor = state.best;
    while (true) {
        if (!chain.insert(cursor).second)
            return {PathStatus::noPath, {}, "cycle detected during reconstruction"};
        reversed.push_back(cursor);
        if (cursor == request.start) break;
        const auto record = state.records.find(cursor);
        if (record == state.records.end() || !record->second.hasParent)
            return {PathStatus::noPath, {}, "broken parent chain"};
        cursor = record->second.parent;
    }
    std::reverse(reversed.begin(), reversed.end());

    Path path;
    path.expandedNodes = state.expanded;
    path.lineOfSightChecks = state.lineOfSightChecks;
    path.volumeRevision = request.revision;
    path.points.reserve(reversed.size() + 2);
    const auto requestedStartVoxel = request.volume.worldToVoxel(request.requestedStart);
    const Vec3 safeStart = requestedStartVoxel && *requestedStartVoxel == request.start &&
                                   request.volume.traversable(request.start, request.options.agentRadius)
                               ? request.requestedStart
                               : request.volume.voxelCenter(request.start);
    path.points.push_back({safeStart, request.volume.id(), request.start});
    for (std::size_t index = 1; index + 1 < reversed.size(); ++index)
        path.points.push_back({request.volume.voxelCenter(reversed[index]), request.volume.id(),
                               reversed[index]});
    const auto requestedGoalVoxel = request.volume.worldToVoxel(request.requestedGoal);
    const Vec3 endPosition = state.reached && requestedGoalVoxel &&
                                     *requestedGoalVoxel == state.best &&
                                     request.volume.traversable(state.best, request.options.agentRadius)
                                 ? request.requestedGoal
                                 : request.volume.voxelCenter(state.best);
    path.points.push_back({endPosition, request.volume.id(), state.best});
    path.cost = pathLength(path);
    if (request.options.shortcutPath) shortcut(path, request.volume, request.options.agentRadius);
    if (request.options.smoothingSubdivisions > 0)
        smooth(path, request.volume, request.options.smoothingSubdivisions,
               request.options.agentRadius);
    if (request.volume.revision() != request.revision)
        return {PathStatus::staleVolume, {}, "volume changed while finalizing path"};
    path.cost = pathLength(path);
    return {state.reached ? PathStatus::success : PathStatus::partial, std::move(path),
            state.reached ? "" : "partial path"};
}

} // namespace beyond_the_stars::pathfinding_detail
