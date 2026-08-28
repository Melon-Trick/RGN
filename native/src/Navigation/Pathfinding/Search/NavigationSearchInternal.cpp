#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchInternal.h>

#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationDiagnostics.h>

#include <algorithm>
#include <array>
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
           options.preferredClearance >= 0.0F &&
           std::isfinite(options.preferredClearance) &&
           options.clearanceWeight >= 0.0F &&
           std::isfinite(options.clearanceWeight) &&
           options.fixedTraversalCost >= 0.0F && std::isfinite(options.fixedTraversalCost) &&
           options.postProcessCostTolerance >= 0.0F &&
           std::isfinite(options.postProcessCostTolerance) &&
           options.corridorSampleSpacing >= 0.0F &&
           std::isfinite(options.corridorSampleSpacing) &&
           options.trajectoryMaximumSpeed > 0.0F &&
           std::isfinite(options.trajectoryMaximumSpeed) &&
           options.trajectoryMaximumLateralAcceleration > 0.0F &&
           std::isfinite(options.trajectoryMaximumLateralAcceleration) &&
           options.initialDirection.finite() &&
           options.initialDirection.lengthSquared() > 1.0e-8F &&
           options.minimumTurningRadius >= 0.0F &&
           std::isfinite(options.minimumTurningRadius) &&
           options.maximumKinematicTurnRadiansPerStep >= 0.0F &&
           options.maximumKinematicTurnRadiansPerStep <=
               3.14159265358979323846F &&
           std::isfinite(options.maximumKinematicTurnRadiansPerStep) &&
           options.maximumPitchRadians >= 0.0F &&
           options.maximumPitchRadians <= 1.57079632679489661923F &&
           std::isfinite(options.maximumPitchRadians) &&
           options.verticalMovementCostMultiplier >= 1.0F &&
           std::isfinite(options.verticalMovementCostMultiplier) &&
           options.reverseCostMultiplier >= 1.0F &&
           std::isfinite(options.reverseCostMultiplier) &&
           options.goalDirection.finite() &&
           options.goalDirection.lengthSquared() > 1.0e-8F &&
           options.goalDirectionToleranceRadians >= 0.0F &&
           options.goalDirectionToleranceRadians <=
               3.14159265358979323846F &&
           std::isfinite(options.goalDirectionToleranceRadians) &&
           (!options.useHierarchy ||
            (options.hierarchicalMinimumDistanceVoxels > 0 &&
             options.maximumHierarchyExpandedNodes > 0)) &&
           (options.connectivity == 6 || options.connectivity == 18 || options.connectivity == 26) &&
           (options.heuristic == Heuristic::euclidean || options.heuristic == Heuristic::manhattan);
}

std::optional<PathResult> interrupted(const QueryOptions& options) {
    if (options.cancellationFlag && options.cancellationFlag->load())
        return PathResult{PathStatus::cancelled, {}, "path query cancelled"};
    if (std::chrono::steady_clock::now() >= options.deadline)
        return PathResult{PathStatus::timedOut, {}, "path query deadline exceeded"};
    return std::nullopt;
}

HierarchyCorridor buildHierarchyCorridor(
    const Volume& volume, Int3 start, Int3 goal, const QueryOptions& options) {
    HierarchyCorridor result;
    if (!options.useHierarchy || volume.hierarchyLayerCount() == 0) return result;
    const auto delta = static_cast<std::size_t>(std::max({
        std::abs(goal.x - start.x), std::abs(goal.y - start.y),
        std::abs(goal.z - start.z)}));
    if (delta < options.hierarchicalMinimumDistanceVoxels) return result;

    const std::size_t availableLayers = volume.hierarchyLayerCount();
    result.layer = 0;
    result.scale = 2;
    while (static_cast<std::size_t>(result.layer) + 1 < availableLayers &&
           delta / result.scale > options.hierarchicalMinimumDistanceVoxels) {
        ++result.layer;
        result.scale *= 2U;
    }
    const auto coarse = [&](Int3 value) {
        const auto scale = static_cast<std::int32_t>(result.scale);
        return Int3{value.x / scale, value.y / scale, value.z / scale};
    };
    const Int3 coarseStart = coarse(start);
    const Int3 coarseGoal = coarse(goal);
    const Int3 dimensions = volume.dimensions();
    const auto coarseDimension = [&](std::int32_t value) {
        return (value + static_cast<std::int32_t>(result.scale) - 1) /
               static_cast<std::int32_t>(result.scale);
    };
    const Int3 coarseDimensions{coarseDimension(dimensions.x), coarseDimension(dimensions.y),
                                coarseDimension(dimensions.z)};
    const auto inside = [&](Int3 value) {
        return value.x >= 0 && value.y >= 0 && value.z >= 0 &&
               value.x < coarseDimensions.x && value.y < coarseDimensions.y &&
               value.z < coarseDimensions.z;
    };
    const auto blocked = [&](Int3 value) {
        if (value == coarseStart || value == coarseGoal) return false;
        return volume.fullyOccupiedChildrenMask(result.layer, spatialEncode(value)) == 0xFFU;
    };

    Records records;
    OpenSet open;
    Record& first = records[coarseStart];
    first.g = 0.0F;
    first.parent = coarseStart;
    first.hasParent = true;
    open.push({heuristicCost(coarseStart, coarseGoal, Heuristic::euclidean, 1.0F),
               0.0F, coarseStart});
    constexpr std::array<Int3, 6> offsets{{{1,0,0},{-1,0,0},{0,1,0},
                                           {0,-1,0},{0,0,1},{0,0,-1}}};
    bool reached{};
    while (!open.empty() && result.expandedNodes < options.maximumHierarchyExpandedNodes) {
        if ((result.expandedNodes & 0xFFU) == 0 && interrupted(options))
            return {};
        const QueueEntry entry = open.top();
        open.pop();
        auto found = records.find(entry.coordinate);
        if (found == records.end() || found->second.closed ||
            entry.g > found->second.g + 1.0e-5F) continue;
        found->second.closed = true;
        ++result.expandedNodes;
        if (entry.coordinate == coarseGoal) {
            reached = true;
            break;
        }
        for (const Int3 offset : offsets) {
            const Int3 next = entry.coordinate + offset;
            if (!inside(next) || blocked(next)) continue;
            const float candidate = found->second.g + 1.0F;
            Record& record = records[next];
            if (record.closed || candidate + 1.0e-5F >= record.g) continue;
            record.g = candidate;
            record.parent = entry.coordinate;
            record.hasParent = true;
            open.push({candidate + heuristicCost(
                                      next, coarseGoal, Heuristic::euclidean, 1.0F),
                       candidate, next});
        }
    }
    if (!reached) return result;

    std::vector<Int3> reversed;
    Int3 cursor = coarseGoal;
    while (true) {
        reversed.push_back(cursor);
        if (cursor == coarseStart) break;
        const auto found = records.find(cursor);
        if (found == records.end() || !found->second.hasParent) {
            result.cells.clear();
            return result;
        }
        cursor = found->second.parent;
    }
    for (const Int3 cell : reversed)
        for (std::int32_t z = -1; z <= 1; ++z)
            for (std::int32_t y = -1; y <= 1; ++y)
                for (std::int32_t x = -1; x <= 1; ++x) {
                    const Int3 expanded = cell + Int3{x,y,z};
                    if (inside(expanded)) result.cells.insert(expanded);
                }
    return result;
}

bool withinHierarchyCorridor(const SearchRequest& request, Int3 coordinate) noexcept {
    if (!request.corridor || !request.corridor->active()) return true;
    const auto scale = static_cast<std::int32_t>(request.corridor->scale);
    return request.corridor->cells.contains(
        {coordinate.x / scale, coordinate.y / scale, coordinate.z / scale});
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
    float result{};
    if (request.options.traversalCostCalculator) {
        const float value = request.options.traversalCostCalculator->cost(
            request.volume, from, to);
        result = std::isfinite(value) && value >= 0.0F
                     ? value : std::numeric_limits<float>::infinity();
    } else if (request.options.fixedTraversalCost > 0.0F) {
        result = request.options.fixedTraversalCost;
    } else {
        result = heuristicCost(
            from, to, Heuristic::euclidean, request.volume.voxelSize());
    }
    if (request.options.queryFilter) {
        const float multiplier = request.options.queryFilter->costMultiplier(
            request.volume, from, to);
        if (!std::isfinite(multiplier) || multiplier < 1.0F)
            return std::numeric_limits<float>::infinity();
        result *= multiplier;
    }
    if (!std::isfinite(result) || request.options.clearanceWeight <= 0.0F ||
        request.options.preferredClearance <= 0.0F)
        return result;

    const Vec3 start = request.volume.voxelCenter(from);
    const Vec3 end = request.volume.voxelCenter(to);
    const float segmentLength = distance(start, end);
    const auto sampleCount = std::max<std::size_t>(
        1, static_cast<std::size_t>(
               std::ceil(segmentLength / request.volume.voxelSize())));
    float maximumDeficit{};
    for (std::size_t sample = 1; sample <= sampleCount; ++sample) {
        const float alpha = static_cast<float>(sample) /
                            static_cast<float>(sampleCount);
        const auto coordinate = request.volume.worldToVoxel(
            start + (end - start) * alpha);
        if (!coordinate) return std::numeric_limits<float>::infinity();
        const float available = request.volume.clearance(
            *coordinate, request.options.preferredClearance);
        maximumDeficit = std::max(
            maximumDeficit,
            std::clamp((request.options.preferredClearance - available) /
                           request.options.preferredClearance,
                       0.0F, 1.0F));
    }
    return result *
           (1.0F + request.options.clearanceWeight * maximumDeficit);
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
    if (request.options.observer)
        request.options.observer->expanded(
            request.volume.id(), entry.coordinate, entry.g);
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
    const Int3 components[3]{{offset.x,0,0},{0,offset.y,0},{0,0,offset.z}};
    for (std::uint32_t mask = 1; mask < 7; ++mask) {
        Int3 intermediate = from;
        for (std::size_t axis = 0; axis < 3; ++axis)
            if ((mask & (1U << axis)) != 0)
                intermediate = intermediate + components[axis];
        if (intermediate == from || intermediate == to) continue;
        if (!request.volume.contains(intermediate) ||
            !request.volume.traversable(
                intermediate, request.options.agentRadius))
            return false;
        if (request.options.queryFilter &&
            (!request.options.queryFilter->allow(
                 request.volume, from, intermediate) ||
             !request.options.queryFilter->allow(
                 request.volume, intermediate, to)))
            return false;
    }
    return true;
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
    Path path;
    path.points = {{safeStart, request.volume.id(), request.start},
                   {safeGoal, request.volume.id(), request.goal}};
    path.cost = distance(safeStart, safeGoal);
    path.volumeRevision = request.revision;
    path.volumeRevisions = {{request.volume.id(), request.revision}};
    if (request.corridor) {
        path.hierarchyLayer = request.corridor->layer;
        path.hierarchyExpandedNodes = request.corridor->expandedNodes;
    }
    if (!NavigationPathPostProcessor::process(
            path, request.volume, request.options))
        return {PathStatus::noPath, {},
                "path post-processing could not preserve query constraints"};
    path.cost = path.length;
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

    const auto terminal = state.records.find(state.best);
    if (terminal == state.records.end() || !std::isfinite(terminal->second.g))
        return {PathStatus::noPath, {}, "missing terminal search cost"};
    const float searchCost = terminal->second.g;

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
    path.volumeRevisions = {{request.volume.id(), request.revision}};
    if (request.corridor) {
        path.hierarchyLayer = request.corridor->layer;
        path.hierarchyExpandedNodes = request.corridor->expandedNodes;
    }
    path.points.reserve(reversed.size());
    for (const Int3 coordinate : reversed)
        path.points.push_back({request.volume.voxelCenter(coordinate), request.volume.id(),
                               coordinate});

    const auto requestedStartVoxel = request.volume.worldToVoxel(request.requestedStart);
    if (requestedStartVoxel && *requestedStartVoxel == request.start &&
        request.volume.traversable(request.start, request.options.agentRadius) &&
        (path.points.size() == 1 ||
         NavigationPathPostProcessor::evaluateSegment(
             request.volume, request.requestedStart,
             path.points[1].position, request.options).valid))
        path.points.front().position = request.requestedStart;

    const auto requestedGoalVoxel = request.volume.worldToVoxel(request.requestedGoal);
    if (state.reached && requestedGoalVoxel && *requestedGoalVoxel == state.best &&
        request.volume.traversable(state.best, request.options.agentRadius) &&
        (path.points.size() == 1 ||
         NavigationPathPostProcessor::evaluateSegment(
             request.volume, path.points[path.points.size() - 2].position,
             request.requestedGoal, request.options).valid))
        path.points.back().position = request.requestedGoal;
    const bool hasTraversalPolicy = request.options.queryFilter ||
                                    request.options.traversalCostCalculator ||
                                    request.options.fixedTraversalCost > 0.0F ||
                                    request.options.clearanceWeight > 0.0F;
    if (!NavigationPathPostProcessor::process(
            path, request.volume, request.options))
        return {PathStatus::noPath, {},
                "path post-processing could not preserve query constraints"};
    if (request.volume.revision() != request.revision)
        return {PathStatus::staleVolume, {}, "volume changed while finalizing path"};
    path.length = pathLength(path);
    path.cost = hasTraversalPolicy ? searchCost : path.length;
    return {state.reached ? PathStatus::success : PathStatus::partial, std::move(path),
            state.reached ? "" : "partial path"};
}

} // namespace beyond_the_stars::pathfinding_detail
