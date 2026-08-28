#include <BeyondTheStars/Navigation/Pathfinding/Search/PathQuery.h>

#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathHeuristicCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationPathTraversalCostCalculator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

namespace beyond_the_stars::pathfinding_detail {
namespace {

struct HierarchyNodeRecord {
    float pathCost{std::numeric_limits<float>::infinity()};
    Int3 parent{};
    bool hasParent{};
    bool closed{};
};

struct PendingHierarchyNode {
    float estimatedTotalCost{};
    float pathCost{};
    Int3 coordinate{};
};

struct PendingHierarchyNodeOrder {
    [[nodiscard]] bool operator()(
        const PendingHierarchyNode& lhs,
        const PendingHierarchyNode& rhs) const noexcept {
        if (lhs.estimatedTotalCost != rhs.estimatedTotalCost)
            return lhs.estimatedTotalCost > rhs.estimatedTotalCost;
        return lhs.pathCost < rhs.pathCost;
    }
};

using HierarchyNodeRecords =
    std::unordered_map<Int3, HierarchyNodeRecord, Int3Hash>;
using HierarchyFrontier = std::priority_queue<
    PendingHierarchyNode, std::vector<PendingHierarchyNode>,
    PendingHierarchyNodeOrder>;

} // namespace

bool validPathQuery(
    Vec3 start, Vec3 goal, const QueryOptions& options) noexcept {
    return start.finite() && goal.finite() &&
           options.maximumExpandedNodes > 0 &&
           options.heuristicWeight >= 0.0F &&
           std::isfinite(options.heuristicWeight) &&
           options.agentRadius >= 0.0F &&
           std::isfinite(options.agentRadius) &&
           options.preferredClearance >= 0.0F &&
           std::isfinite(options.preferredClearance) &&
           options.clearanceWeight >= 0.0F &&
           std::isfinite(options.clearanceWeight) &&
           options.fixedTraversalCost >= 0.0F &&
           std::isfinite(options.fixedTraversalCost) &&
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
           (options.connectivity == 6 || options.connectivity == 18 ||
            options.connectivity == 26) &&
           (options.heuristic == Heuristic::euclidean ||
            options.heuristic == Heuristic::manhattan);
}

std::optional<PathResult> queryInterruption(
    const QueryOptions& options) {
    if (options.cancellationFlag && options.cancellationFlag->load())
        return PathResult{
            PathStatus::cancelled, {}, "path query cancelled"};
    if (std::chrono::steady_clock::now() >= options.deadline)
        return PathResult{
            PathStatus::timedOut, {}, "path query deadline exceeded"};
    return std::nullopt;
}

HierarchyCorridor buildHierarchyCorridor(
    const Volume& volume, Int3 start, Int3 goal,
    const QueryOptions& options) {
    HierarchyCorridor result;
    if (!options.useHierarchy || volume.hierarchyLayerCount() == 0)
        return result;

    const auto distanceInVoxels = static_cast<std::size_t>(std::max({
        std::abs(goal.x - start.x), std::abs(goal.y - start.y),
        std::abs(goal.z - start.z)}));
    if (distanceInVoxels < options.hierarchicalMinimumDistanceVoxels)
        return result;

    const std::size_t availableLayers = volume.hierarchyLayerCount();
    result.layer = 0;
    result.scale = 2;
    while (static_cast<std::size_t>(result.layer) + 1 < availableLayers &&
           distanceInVoxels / result.scale >
               options.hierarchicalMinimumDistanceVoxels) {
        ++result.layer;
        result.scale *= 2U;
    }

    const auto toCoarseCoordinate = [&](Int3 coordinate) {
        const auto scale = static_cast<std::int32_t>(result.scale);
        return Int3{
            coordinate.x / scale, coordinate.y / scale,
            coordinate.z / scale};
    };
    const Int3 coarseStart = toCoarseCoordinate(start);
    const Int3 coarseGoal = toCoarseCoordinate(goal);
    const Int3 dimensions = volume.dimensions();
    const auto coarseDimension = [&](std::int32_t value) {
        return (value + static_cast<std::int32_t>(result.scale) - 1) /
               static_cast<std::int32_t>(result.scale);
    };
    const Int3 coarseDimensions{
        coarseDimension(dimensions.x), coarseDimension(dimensions.y),
        coarseDimension(dimensions.z)};
    const auto inside = [&](Int3 coordinate) {
        return coordinate.x >= 0 && coordinate.y >= 0 &&
               coordinate.z >= 0 &&
               coordinate.x < coarseDimensions.x &&
               coordinate.y < coarseDimensions.y &&
               coordinate.z < coarseDimensions.z;
    };
    const auto blocked = [&](Int3 coordinate) {
        if (coordinate == coarseStart || coordinate == coarseGoal)
            return false;
        return volume.fullyOccupiedChildrenMask(
                   result.layer, spatialEncode(coordinate)) == 0xFFU;
    };

    HierarchyNodeRecords records;
    HierarchyFrontier frontier;
    HierarchyNodeRecord& startRecord = records[coarseStart];
    startRecord.pathCost = 0.0F;
    startRecord.parent = coarseStart;
    startRecord.hasParent = true;
    frontier.push({
        estimateCost(
            coarseStart, coarseGoal, Heuristic::euclidean, 1.0F),
        0.0F, coarseStart});

    constexpr std::array<Int3, 6> offsets{{
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
        {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};
    bool reachedGoal{};
    while (!frontier.empty() &&
           result.expandedNodes < options.maximumHierarchyExpandedNodes) {
        if ((result.expandedNodes & 0xFFU) == 0 &&
            queryInterruption(options))
            return {};

        const PendingHierarchyNode pending = frontier.top();
        frontier.pop();
        auto found = records.find(pending.coordinate);
        if (found == records.end() || found->second.closed ||
            pending.pathCost > found->second.pathCost + 1.0e-5F)
            continue;

        found->second.closed = true;
        ++result.expandedNodes;
        if (pending.coordinate == coarseGoal) {
            reachedGoal = true;
            break;
        }

        for (const Int3 offset : offsets) {
            const Int3 next = pending.coordinate + offset;
            if (!inside(next) || blocked(next)) continue;
            const float candidate = found->second.pathCost + 1.0F;
            HierarchyNodeRecord& record = records[next];
            if (record.closed ||
                candidate + 1.0e-5F >= record.pathCost)
                continue;
            record.pathCost = candidate;
            record.parent = pending.coordinate;
            record.hasParent = true;
            frontier.push({
                candidate + estimateCost(
                    next, coarseGoal, Heuristic::euclidean, 1.0F),
                candidate, next});
        }
    }
    if (!reachedGoal) return result;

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
                    const Int3 expanded = cell + Int3{x, y, z};
                    if (inside(expanded)) result.cells.insert(expanded);
                }
    return result;
}

bool withinHierarchyCorridor(
    const PreparedPathQuery& query, Int3 coordinate) noexcept {
    if (!query.corridor || !query.corridor->active()) return true;
    const auto scale = static_cast<std::int32_t>(query.corridor->scale);
    return query.corridor->cells.contains({
        coordinate.x / scale, coordinate.y / scale,
        coordinate.z / scale});
}

float estimateCost(
    Int3 from, Int3 to, Heuristic heuristic, float voxelSize) noexcept {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize *
           (heuristic == Heuristic::manhattan
                ? x + y + z
                : std::sqrt(x * x + y * y + z * z));
}

float estimateCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept {
    if (query.options.heuristicCalculator) {
        const float value = query.options.heuristicCalculator->estimate(
            from, to, query.volume.voxelSize());
        return std::isfinite(value) && value >= 0.0F
                   ? value
                   : std::numeric_limits<float>::infinity();
    }
    return estimateCost(
        from, to, query.options.heuristic, query.volume.voxelSize());
}

float transitionCost(
    const PreparedPathQuery& query, Int3 from, Int3 to) noexcept {
    float result{};
    if (query.options.traversalCostCalculator) {
        const float value = query.options.traversalCostCalculator->cost(
            query.volume, from, to);
        result = std::isfinite(value) && value >= 0.0F
                     ? value
                     : std::numeric_limits<float>::infinity();
    } else if (query.options.fixedTraversalCost > 0.0F) {
        result = query.options.fixedTraversalCost;
    } else {
        result = estimateCost(
            from, to, Heuristic::euclidean,
            query.volume.voxelSize());
    }

    if (query.options.queryFilter) {
        const float multiplier = query.options.queryFilter->costMultiplier(
            query.volume, from, to);
        if (!std::isfinite(multiplier) || multiplier < 1.0F)
            return std::numeric_limits<float>::infinity();
        result *= multiplier;
    }
    if (!std::isfinite(result) ||
        query.options.clearanceWeight <= 0.0F ||
        query.options.preferredClearance <= 0.0F)
        return result;

    const Vec3 start = query.volume.voxelCenter(from);
    const Vec3 end = query.volume.voxelCenter(to);
    const float segmentLength = distance(start, end);
    const auto sampleCount = std::max<std::size_t>(
        1, static_cast<std::size_t>(
               std::ceil(segmentLength / query.volume.voxelSize())));
    float maximumDeficit{};
    for (std::size_t sample = 1; sample <= sampleCount; ++sample) {
        const float alpha = static_cast<float>(sample) /
                            static_cast<float>(sampleCount);
        const auto coordinate = query.volume.worldToVoxel(
            start + (end - start) * alpha);
        if (!coordinate)
            return std::numeric_limits<float>::infinity();
        const float available = query.volume.clearance(
            *coordinate, query.options.preferredClearance);
        maximumDeficit = std::max(
            maximumDeficit,
            std::clamp(
                (query.options.preferredClearance - available) /
                    query.options.preferredClearance,
                0.0F, 1.0F));
    }
    return result *
           (1.0F + query.options.clearanceWeight * maximumDeficit);
}

} // namespace beyond_the_stars::pathfinding_detail
