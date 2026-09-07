#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/search/hierarchy_corridor.h>
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/planning/search/search_cost.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>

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
    [[nodiscard]] bool operator()(const PendingHierarchyNode& lhs,
                                  const PendingHierarchyNode& rhs) const noexcept {
        if (lhs.estimatedTotalCost != rhs.estimatedTotalCost)
            return lhs.estimatedTotalCost > rhs.estimatedTotalCost;
        return lhs.pathCost < rhs.pathCost;
    }
};

using HierarchyNodeRecords = foundation_detail::BudgetMap<Int3, HierarchyNodeRecord, Int3Hash>;
using HierarchyFrontier = std::priority_queue<PendingHierarchyNode,
                                              foundation_detail::BudgetVector<PendingHierarchyNode>,
                                              PendingHierarchyNodeOrder>;

} // namespace

HierarchyCorridor buildHierarchyCorridor(const Volume& volume,
                                         Int3 start,
                                         Int3 goal,
                                         const QueryOptions& options,
                                         foundation_detail::BudgetMemoryResource* scratch) {
    HierarchyCorridor result(scratch);
    if (!options.hierarchy.enabled || volume.hierarchyLayerCount() == 0)
        return result;

    const auto distanceInVoxels = static_cast<std::size_t>(std::max(
        {std::abs(goal.x - start.x), std::abs(goal.y - start.y), std::abs(goal.z - start.z)}));
    if (distanceInVoxels < options.hierarchy.minimumDistanceVoxels)
        return result;

    const std::size_t availableLayers = volume.hierarchyLayerCount();
    result.layer = 0;
    result.scale = 2;
    while (static_cast<std::size_t>(result.layer) + 1 < availableLayers
           && distanceInVoxels / result.scale > options.hierarchy.minimumDistanceVoxels) {
        ++result.layer;
        result.scale *= 2U;
    }

    const auto toCoarseCoordinate = [&](Int3 coordinate) {
        const auto scale = static_cast<std::int32_t>(result.scale);
        return Int3{coordinate.x / scale, coordinate.y / scale, coordinate.z / scale};
    };
    const Int3 coarseStart = toCoarseCoordinate(start);
    const Int3 coarseGoal = toCoarseCoordinate(goal);
    const Int3 dimensions = volume.dimensions();
    const auto coarseDimension = [&](std::int32_t value) {
        return (value + static_cast<std::int32_t>(result.scale) - 1)
               / static_cast<std::int32_t>(result.scale);
    };
    const Int3 coarseDimensions{coarseDimension(dimensions.x),
                                coarseDimension(dimensions.y),
                                coarseDimension(dimensions.z)};
    const auto inside = [&](Int3 coordinate) {
        return coordinate.x >= 0 && coordinate.y >= 0 && coordinate.z >= 0
               && coordinate.x < coarseDimensions.x && coordinate.y < coarseDimensions.y
               && coordinate.z < coarseDimensions.z;
    };
    const auto blocked = [&](Int3 coordinate) {
        if (coordinate == coarseStart || coordinate == coarseGoal)
            return false;
        return volume.fullyOccupiedChildrenMask(result.layer, spatialEncode(coordinate)) == 0xFFU;
    };

    HierarchyNodeRecords records(scratch);
    HierarchyFrontier frontier(PendingHierarchyNodeOrder{},
                               foundation_detail::BudgetVector<PendingHierarchyNode>(scratch));
    HierarchyNodeRecord& startRecord = records[coarseStart];
    startRecord.pathCost = 0.0F;
    startRecord.parent = coarseStart;
    startRecord.hasParent = true;
    frontier.push(
        {estimateCost(coarseStart, coarseGoal, Heuristic::euclidean, 1.0F), 0.0F, coarseStart});

    constexpr std::array<Int3, 6> offsets{
        {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};
    bool reachedGoal{};
    while (!frontier.empty() && result.expandedNodes < options.hierarchy.maximumExpandedNodes) {
        if ((result.expandedNodes & 0xFFU) == 0 && queryInterruption(options))
            return {};

        const PendingHierarchyNode pending = frontier.top();
        frontier.pop();
        auto found = records.find(pending.coordinate);
        if (found == records.end() || found->second.closed
            || pending.pathCost > found->second.pathCost + 1.0e-5F)
            continue;

        found->second.closed = true;
        ++result.expandedNodes;
        if (pending.coordinate == coarseGoal) {
            reachedGoal = true;
            break;
        }

        for (const Int3 offset : offsets) {
            const Int3 next = pending.coordinate + offset;
            if (!inside(next) || blocked(next))
                continue;
            const float candidate = found->second.pathCost + 1.0F;
            HierarchyNodeRecord& record = records[next];
            if (record.closed || candidate + 1.0e-5F >= record.pathCost)
                continue;
            record.pathCost = candidate;
            record.parent = pending.coordinate;
            record.hasParent = true;
            frontier.push({candidate + estimateCost(next, coarseGoal, Heuristic::euclidean, 1.0F),
                           candidate,
                           next});
        }
    }
    if (!reachedGoal)
        return result;

    foundation_detail::BudgetVector<Int3> reversed(scratch);
    Int3 cursor = coarseGoal;
    while (true) {
        reversed.push_back(cursor);
        if (cursor == coarseStart)
            break;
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
                    if (inside(expanded))
                        result.cells.insert(expanded);
                }
    return result;
}

bool withinHierarchyCorridor(const PreparedPathQuery& query, Int3 coordinate) noexcept {
    if (!query.corridor || !query.corridor->active())
        return true;
    const auto scale = static_cast<std::int32_t>(query.corridor->scale);
    return query.corridor->cells.contains(
        {coordinate.x / scale, coordinate.y / scale, coordinate.z / scale});
}

} // namespace beyond_the_stars::pathfinding_detail
