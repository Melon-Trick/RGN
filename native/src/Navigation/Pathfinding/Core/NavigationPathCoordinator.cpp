#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathCoordinator.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPath.h>

#include <BeyondTheStars/Navigation/NavigationUtils.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <vector>

namespace beyond_the_stars {
namespace {

std::pair<Vec3, Vec3> portalEndpoints(const Aabb& from, const Aabb& to) {
    if (from.intersects(to)) {
        const Aabb overlap{{std::max(from.min.x, to.min.x), std::max(from.min.y, to.min.y),
                            std::max(from.min.z, to.min.z)},
                           {std::min(from.max.x, to.max.x), std::min(from.max.y, to.max.y),
                            std::min(from.max.z, to.max.z)}};
        const Vec3 center = overlap.center();
        return {center, center};
    }
    return {from.closestPoint(to.center()), to.closestPoint(from.center())};
}

template <typename VolumePointer>
PathResult findVolumes(
    std::span<const VolumePointer> volumes, Vec3 start, Vec3 goal,
    const QueryOptions& options, float maximumInterVolumeGap,
    std::span<const VolumeId> preferredVolumeRoute) {
    if (!start.finite() || !goal.finite() || !std::isfinite(maximumInterVolumeGap) ||
        maximumInterVolumeGap < 0.0F || volumes.empty())
        return {PathStatus::invalidRequest, {}, "invalid coordinated path query"};
    for (const auto& volume : volumes)
        if (!volume) return {PathStatus::invalidRequest, {}, "null volume in coordinated query"};

    const auto choose = [&](Vec3 position) -> std::size_t {
        std::size_t best = volumes.size();
        for (std::size_t index = 0; index < volumes.size(); ++index)
            if (volumes[index]->contains(position) &&
                (best == volumes.size() ||
                 volumes[index]->voxelSize() < volumes[best]->voxelSize())) best = index;
        return best;
    };
    const std::size_t startIndex = choose(start);
    const std::size_t goalIndex = choose(goal);
    if (startIndex == volumes.size() || goalIndex == volumes.size())
        return {PathStatus::invalidRequest, {},
                "start and goal must be inside registered volumes"};
    NavigationVolumePathfinder pathfinder;
    if (startIndex == goalIndex) return pathfinder.find(*volumes[startIndex], start, goal, options);

    std::vector<std::size_t> route;
    if (!preferredVolumeRoute.empty()) {
        route.reserve(preferredVolumeRoute.size());
        for (const VolumeId id : preferredVolumeRoute) {
            const auto found = std::find_if(
                volumes.begin(), volumes.end(),
                [&](const auto& volume) { return volume->id() == id; });
            if (found == volumes.end()) {
                route.clear();
                break;
            }
            route.push_back(static_cast<std::size_t>(found - volumes.begin()));
        }
        if (route.empty() || route.front() != startIndex ||
            route.back() != goalIndex)
            route.clear();
    }
    if (route.empty()) {
        struct Entry { float cost; std::size_t index; };
        struct Greater {
            bool operator()(const Entry& lhs, const Entry& rhs) const noexcept {
                return lhs.cost > rhs.cost;
            }
        };
        std::priority_queue<Entry, std::vector<Entry>, Greater> pending;
        std::vector<float> costs(
            volumes.size(), std::numeric_limits<float>::infinity());
        std::vector<std::size_t> parents(volumes.size(), volumes.size());
        costs[startIndex] = 0.0F;
        pending.push({0.0F, startIndex});
        while (!pending.empty()) {
            const Entry current = pending.top();
            pending.pop();
            if (current.cost > costs[current.index]) continue;
            if (current.index == goalIndex) break;
            for (std::size_t next = 0; next < volumes.size(); ++next) {
                if (next == current.index) continue;
                const float gap = boxDistance(
                    volumes[current.index]->volumeBounds(),
                    volumes[next]->volumeBounds());
                if (gap > maximumInterVolumeGap) continue;
                const float candidate = current.cost + gap + distance(
                    volumes[current.index]->volumeBounds().center(),
                    volumes[next]->volumeBounds().center());
                if (candidate < costs[next]) {
                    costs[next] = candidate;
                    parents[next] = current.index;
                    pending.push({candidate, next});
                }
            }
        }
        if (!std::isfinite(costs[goalIndex]))
            return {PathStatus::noPath, {}, "no connected volume route"};
        for (std::size_t cursor = goalIndex; cursor != volumes.size();
             cursor = parents[cursor]) {
            route.push_back(cursor);
            if (cursor == startIndex) break;
        }
        if (route.empty() || route.back() != startIndex)
            return {PathStatus::noPath, {}, "broken volume route"};
        std::reverse(route.begin(), route.end());
    }

    Path combined;
    Vec3 segmentStart = start;
    for (std::size_t routeIndex = 0; routeIndex < route.size(); ++routeIndex) {
        const std::size_t currentIndex = route[routeIndex];
        Vec3 segmentGoal = goal;
        Vec3 nextEntry{};
        if (routeIndex + 1 < route.size()) {
            const auto endpoints = portalEndpoints(
                volumes[currentIndex]->volumeBounds(),
                volumes[route[routeIndex + 1]]->volumeBounds());
            segmentGoal = endpoints.first;
            nextEntry = endpoints.second;
        }
        PathResult segment = pathfinder.find(
            *volumes[currentIndex], segmentStart, segmentGoal, options);
        if (!segment) return segment;
        combined.expandedNodes += segment.path.expandedNodes;
        combined.lineOfSightChecks += segment.path.lineOfSightChecks;
        combined.hierarchyExpandedNodes += segment.path.hierarchyExpandedNodes;
        combined.hierarchyFallback = combined.hierarchyFallback || segment.path.hierarchyFallback;
        if (segment.path.hierarchyLayer != NodeAddress::invalidLayer &&
            (combined.hierarchyLayer == NodeAddress::invalidLayer ||
             segment.path.hierarchyLayer > combined.hierarchyLayer))
            combined.hierarchyLayer = segment.path.hierarchyLayer;
        if (!combined.points.empty() && !segment.path.points.empty() &&
            distanceSquared(combined.points.back().position,
                            segment.path.points.front().position) < 1.0e-8F)
            segment.path.points.erase(segment.path.points.begin());
        combined.points.insert(combined.points.end(), segment.path.points.begin(),
                               segment.path.points.end());
        if (routeIndex + 1 < route.size()) {
            const auto& nextVolume = volumes[route[routeIndex + 1]];
            const auto entryVoxel = nextVolume->closestFree(
                nextEntry, options.agentRadius, options.maximumExpandedNodes);
            if (!entryVoxel)
                return {PathStatus::noPath, {}, "next volume has no free portal entry"};
            nextEntry = nextVolume->voxelCenter(*entryVoxel);
            combined.points.push_back({nextEntry, nextVolume->id(), *entryVoxel});
            segmentStart = nextEntry;
        }
    }
    combined.cost = pathLength(combined);
    return {PathStatus::success, std::move(combined), {}};
}

} // namespace

PathResult NavigationPathCoordinator::find(
    std::span<const std::shared_ptr<Volume>> volumes, Vec3 start, Vec3 goal,
    const QueryOptions& options, float maximumInterVolumeGap,
    std::span<const VolumeId> preferredVolumeRoute) const {
    return findVolumes(
        volumes, start, goal, options, maximumInterVolumeGap,
        preferredVolumeRoute);
}

PathResult NavigationPathCoordinator::find(
    std::span<const std::shared_ptr<const Volume>> volumes, Vec3 start,
    Vec3 goal, const QueryOptions& options, float maximumInterVolumeGap,
    std::span<const VolumeId> preferredVolumeRoute) const {
    return findVolumes(
        volumes, start, goal, options, maximumInterVolumeGap,
        preferredVolumeRoute);
}

} // namespace beyond_the_stars
