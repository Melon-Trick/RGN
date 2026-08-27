#include <beyond_the_stars/navigation.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <queue>
#include <unordered_map>

namespace beyond_the_stars {
namespace {
float boxDistance(const Aabb& lhs, const Aabb& rhs) {
    const float x = std::max({lhs.min.x - rhs.max.x, rhs.min.x - lhs.max.x, 0.0F});
    const float y = std::max({lhs.min.y - rhs.max.y, rhs.min.y - lhs.max.y, 0.0F});
    const float z = std::max({lhs.min.z - rhs.max.z, rhs.min.z - lhs.max.z, 0.0F});
    return std::sqrt(x*x + y*y + z*z);
}

std::pair<Vec3, Vec3> portal(const Aabb& from, const Aabb& to) {
    if (from.intersects(to)) {
        const Aabb overlap{{std::max(from.min.x, to.min.x), std::max(from.min.y, to.min.y), std::max(from.min.z, to.min.z)},
                           {std::min(from.max.x, to.max.x), std::min(from.max.y, to.max.y), std::min(from.max.z, to.max.z)}};
        const Vec3 center = overlap.center();
        return {center, center};
    }
    return {from.closestPoint(to.center()), to.closestPoint(from.center())};
}
} // namespace

bool NavigationSystem::addVolume(std::shared_ptr<Volume> value) {
    if (!value) return false;
    std::unique_lock lock(mutex_);
    if (std::any_of(volumes_.begin(), volumes_.end(), [&](const auto& entry){ return entry->id() == value->id(); })) return false;
    volumes_.push_back(std::move(value));
    return true;
}
bool NavigationSystem::removeVolume(VolumeId id) {
    std::unique_lock lock(mutex_);
    const auto oldSize = volumes_.size();
    std::erase_if(volumes_, [&](const auto& entry){ return entry->id() == id; });
    return volumes_.size() != oldSize;
}
void NavigationSystem::clear() { std::unique_lock lock(mutex_); volumes_.clear(); }
std::shared_ptr<Volume> NavigationSystem::volume(VolumeId id) const {
    std::shared_lock lock(mutex_);
    const auto found = std::find_if(volumes_.begin(), volumes_.end(), [&](const auto& entry){ return entry->id() == id; });
    return found == volumes_.end() ? nullptr : *found;
}
std::shared_ptr<Volume> NavigationSystem::volumeAt(Vec3 position) const {
    std::shared_lock lock(mutex_);
    std::shared_ptr<Volume> best;
    for (const auto& entry : volumes_)
        if (entry->contains(position) && (!best || entry->voxelSize() < best->voxelSize())) best = entry;
    return best;
}
std::vector<VolumeId> NavigationSystem::volumeIds() const {
    std::shared_lock lock(mutex_);
    std::vector<VolumeId> result;
    result.reserve(volumes_.size());
    for (const auto& entry : volumes_) result.push_back(entry->id());
    return result;
}

PathResult NavigationSystem::findPath(const NavigationQuery& query) const {
    std::vector<std::shared_ptr<Volume>> volumes;
    {
        std::shared_lock lock(mutex_);
        volumes = volumes_;
    }
    if (!query.start.finite() || !query.goal.finite() ||
        !std::isfinite(query.maximumInterVolumeGap) || query.maximumInterVolumeGap < 0.0F)
        return {PathStatus::invalidRequest, {}, "invalid navigation query"};
    const auto choose = [&](Vec3 position) -> std::size_t {
        std::size_t best = volumes.size();
        for (std::size_t index = 0; index < volumes.size(); ++index)
            if (volumes[index]->contains(position) && (best == volumes.size() || volumes[index]->voxelSize() < volumes[best]->voxelSize())) best = index;
        return best;
    };
    const std::size_t startIndex = choose(query.start);
    const std::size_t goalIndex = choose(query.goal);
    if (startIndex == volumes.size() || goalIndex == volumes.size())
        return {PathStatus::invalidRequest, {}, "start and goal must be inside registered volumes"};
    Pathfinder pathfinder;
    if (startIndex == goalIndex) return pathfinder.find(*volumes[startIndex], query.start, query.goal, query.pathfinding);

    struct Entry { float cost; std::size_t index; };
    struct Greater { bool operator()(const Entry& lhs, const Entry& rhs) const { return lhs.cost > rhs.cost; } };
    std::priority_queue<Entry, std::vector<Entry>, Greater> pending;
    std::vector<float> costs(volumes.size(), std::numeric_limits<float>::infinity());
    std::vector<std::size_t> parents(volumes.size(), volumes.size());
    costs[startIndex] = 0.0F;
    pending.push({0.0F, startIndex});
    while (!pending.empty()) {
        const Entry current = pending.top(); pending.pop();
        if (current.cost > costs[current.index]) continue;
        if (current.index == goalIndex) break;
        for (std::size_t next = 0; next < volumes.size(); ++next) {
            if (next == current.index) continue;
            const float gap = boxDistance(volumes[current.index]->volumeBounds(), volumes[next]->volumeBounds());
            if (gap > query.maximumInterVolumeGap) continue;
            const float candidate = current.cost + gap + distance(volumes[current.index]->volumeBounds().center(),
                                                                   volumes[next]->volumeBounds().center());
            if (candidate < costs[next]) { costs[next] = candidate; parents[next] = current.index; pending.push({candidate, next}); }
        }
    }
    if (!std::isfinite(costs[goalIndex])) return {PathStatus::noPath, {}, "no connected volume route"};
    std::vector<std::size_t> route;
    for (std::size_t cursor = goalIndex; cursor != volumes.size(); cursor = parents[cursor]) {
        route.push_back(cursor);
        if (cursor == startIndex) break;
    }
    if (route.back() != startIndex) return {PathStatus::noPath, {}, "broken volume route"};
    std::reverse(route.begin(), route.end());

    Path combined;
    Vec3 segmentStart = query.start;
    for (std::size_t routeIndex = 0; routeIndex < route.size(); ++routeIndex) {
        const std::size_t currentIndex = route[routeIndex];
        Vec3 segmentGoal = query.goal;
        Vec3 nextEntry{};
        if (routeIndex + 1 < route.size()) {
            const auto endpoints = portal(volumes[currentIndex]->volumeBounds(), volumes[route[routeIndex + 1]]->volumeBounds());
            segmentGoal = endpoints.first;
            nextEntry = endpoints.second;
        }
        PathResult segment = pathfinder.find(*volumes[currentIndex], segmentStart, segmentGoal, query.pathfinding);
        if (!segment) return segment;
        combined.expandedNodes += segment.path.expandedNodes;
        combined.lineOfSightChecks += segment.path.lineOfSightChecks;
        if (!combined.points.empty() && !segment.path.points.empty() &&
            distanceSquared(combined.points.back().position, segment.path.points.front().position) < 1.0e-8F)
            segment.path.points.erase(segment.path.points.begin());
        combined.points.insert(combined.points.end(), segment.path.points.begin(), segment.path.points.end());
        if (routeIndex + 1 < route.size()) {
            const auto entryVoxel = volumes[route[routeIndex + 1]]->closestFree(nextEntry, query.pathfinding.agentRadius,
                                                                                query.pathfinding.maximumExpandedNodes);
            if (!entryVoxel) return {PathStatus::noPath, {}, "next volume has no free portal entry"};
            nextEntry = volumes[route[routeIndex + 1]]->voxelCenter(*entryVoxel);
            combined.points.push_back({nextEntry, volumes[route[routeIndex + 1]]->id(), *entryVoxel});
            segmentStart = nextEntry;
        }
    }
    combined.cost = pathLength(combined);
    return {PathStatus::success, std::move(combined), {}};
}

} // namespace beyond_the_stars
