#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/path_composer.h>
#include <beyond_the_stars/planning/core/path_query_engine.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

template <typename VolumePointer>
std::size_t chooseVolume(std::span<const VolumePointer> volumes, Vec3 position) {
    std::size_t best = volumes.size();
    for (std::size_t index = 0; index < volumes.size(); ++index)
        if (volumes[index]->contains(position)
            && (best == volumes.size() || volumes[index]->voxelSize() < volumes[best]->voxelSize()))
            best = index;
    return best;
}

template <typename VolumePointer>
PathResult followRoute(std::span<const VolumePointer> volumes,
                       Vec3 start,
                       Vec3 goal,
                       const NavigationRoute& route,
                       const QueryOptions& options) try {
    if (!start.finite() || !goal.finite() || volumes.empty() || !route.valid())
        return {PathStatus::invalidRequest, {}, "invalid coordinated path route"};

    std::optional<foundation_detail::BudgetMemoryResource> admission;
    if (options.execution.memoryBudget)
        admission.emplace(*options.execution.memoryBudget,
                          foundation_detail::BudgetMemoryResource::Reclamation::allowed);
    auto* scratch = admission ? &*admission : nullptr;
    foundation_detail::BudgetMap<VolumeId, std::size_t> indices(scratch);
    indices.reserve(volumes.size());
    for (std::size_t index = 0; index < volumes.size(); ++index) {
        const auto& volume = volumes[index];
        if (!volume || volume->id() == 0 || !indices.emplace(volume->id(), index).second)
            return {PathStatus::invalidRequest, {}, "invalid volume set for coordinated path"};
    }

    foundation_detail::BudgetVector<std::size_t> routeIndices(scratch);
    routeIndices.reserve(route.nodes.size());
    for (const NavigationTopologyNodeId id : route.nodes) {
        const auto found = indices.find(id);
        if (found == indices.end())
            return {PathStatus::invalidRequest,
                    {},
                    "coordinated route references an unavailable volume"};
        routeIndices.push_back(found->second);
    }
    if (!volumes[routeIndices.front()]->contains(start)
        || !volumes[routeIndices.back()]->contains(goal))
        return {PathStatus::invalidRequest, {}, "coordinated route does not match query endpoints"};
    for (std::size_t index = 0; index < route.portals.size(); ++index) {
        const NavigationPortal& portal = route.portals[index];
        if (!volumes[routeIndices[index]]->volumeBounds().contains(portal.exit, 1.0e-4F)
            || !volumes[routeIndices[index + 1]]->volumeBounds().contains(portal.entry, 1.0e-4F))
            return {PathStatus::invalidRequest, {}, "coordinated route contains an invalid portal"};
    }

    if (routeIndices.size() == 1)
        return pathfinding_detail::executePathQuery(
            *volumes[routeIndices.front()], start, goal, options, options.search.algorithm);

    Path combined;
    Vec3 segmentStart = start;
    for (std::size_t routeIndex = 0; routeIndex < routeIndices.size(); ++routeIndex) {
        const std::size_t currentIndex = routeIndices[routeIndex];
        const bool hasPortal = routeIndex < route.portals.size();
        const Vec3 segmentGoal = hasPortal ? route.portals[routeIndex].exit : goal;
        PathResult segment = pathfinding_detail::executePathQuery(
            *volumes[currentIndex], segmentStart, segmentGoal, options, options.search.algorithm);
        if (!segment)
            return segment;
        static_cast<void>(detail::PathComposer::appendSegment(combined, segment.path));
        if (!hasPortal)
            continue;

        const auto& nextVolume = volumes[routeIndices[routeIndex + 1]];
        const NavigationPortal& portal = route.portals[routeIndex];
        const auto entryVoxel = nextVolume->closestFree(portal.entry,
                                                        options.traversal.agentRadius,
                                                        options.search.maximumExpandedNodes,
                                                        scratch);
        if (!entryVoxel)
            return {PathStatus::noPath, {}, "next volume has no free portal entry"};
        const Vec3 nextEntry = nextVolume->voxelCenter(*entryVoxel);
        NavigationPortal traversed = portal;
        traversed.exit = combined.points.back().position;
        traversed.entry = nextEntry;
        const std::size_t entryPoint = detail::PathComposer::appendConnector(
            combined, {nextEntry, nextVolume->id(), *entryVoxel}, portal.traversalCost);
        combined.portalTraversals.push_back({traversed, entryPoint});
        segmentStart = nextEntry;
    }
    return {PathStatus::success, std::move(combined), {}};
} catch (const foundation_detail::MemoryBudgetExceeded&) {
    return {PathStatus::budgetExceeded, {}, "coordinated volume scratch memory budget exceeded"};
}

template <typename VolumePointer>
PathResult findVolumes(std::span<const VolumePointer> volumes,
                       Vec3 start,
                       Vec3 goal,
                       const QueryOptions& options,
                       float maximumInterVolumeGap) {
    if (!start.finite() || !goal.finite() || !std::isfinite(maximumInterVolumeGap)
        || maximumInterVolumeGap < 0.0F || volumes.empty())
        return {PathStatus::invalidRequest, {}, "invalid coordinated path query"};
    for (const auto& volume : volumes)
        if (!volume)
            return {PathStatus::invalidRequest, {}, "null volume in coordinated path query"};

    const std::size_t startIndex = chooseVolume(volumes, start);
    const std::size_t goalIndex = chooseVolume(volumes, goal);
    if (startIndex == volumes.size() || goalIndex == volumes.size())
        return {PathStatus::invalidRequest, {}, "start and goal must be inside registered volumes"};

    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(volumes.size());
    for (const auto& volume : volumes)
        nodes.push_back({volume->id(), volume->volumeBounds()});
    NavigationConnectivityGraph topology;
    if (!topology.rebuild(nodes, maximumInterVolumeGap))
        return {PathStatus::invalidRequest, {}, "invalid coordinated path topology"};
    const NavigationRoute route =
        topology.route(volumes[startIndex]->id(), volumes[goalIndex]->id());
    if (!route)
        return {PathStatus::noPath, {}, "no connected volume route"};
    return followRoute(volumes, start, goal, route, options);
}

} // namespace

PathResult NavigationPlanner::findPath(const Volume& volume,
                                       Vec3 start,
                                       Vec3 goal,
                                       const QueryOptions& options) {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, options.search.algorithm);
}

PathResult NavigationPlanner::findPath(std::span<const std::shared_ptr<Volume>> volumes,
                                       Vec3 start,
                                       Vec3 goal,
                                       const QueryOptions& options,
                                       float maximumInterVolumeGap) {
    return findVolumes(volumes, start, goal, options, maximumInterVolumeGap);
}

PathResult NavigationPlanner::findPath(std::span<const std::shared_ptr<const Volume>> volumes,
                                       Vec3 start,
                                       Vec3 goal,
                                       const QueryOptions& options,
                                       float maximumInterVolumeGap) {
    return findVolumes(volumes, start, goal, options, maximumInterVolumeGap);
}

PathResult NavigationPlanner::findPathAlongRoute(std::span<const std::shared_ptr<Volume>> volumes,
                                                 Vec3 start,
                                                 Vec3 goal,
                                                 const NavigationRoute& route,
                                                 const QueryOptions& options) {
    return followRoute(volumes, start, goal, route, options);
}

PathResult
NavigationPlanner::findPathAlongRoute(std::span<const std::shared_ptr<const Volume>> volumes,
                                      Vec3 start,
                                      Vec3 goal,
                                      const NavigationRoute& route,
                                      const QueryOptions& options) {
    return followRoute(volumes, start, goal, route, options);
}

} // namespace beyond_the_stars
