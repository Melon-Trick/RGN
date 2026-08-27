#include <nav3d/pathfinding.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace nav3d {
namespace {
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
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept {
        if (lhs.f != rhs.f) return lhs.f > rhs.f;
        return lhs.g < rhs.g;
    }
};

float heuristicCost(Int3 from, Int3 to, Heuristic heuristic, float voxelSize) {
    const float x = static_cast<float>(std::abs(to.x - from.x));
    const float y = static_cast<float>(std::abs(to.y - from.y));
    const float z = static_cast<float>(std::abs(to.z - from.z));
    return voxelSize * (heuristic == Heuristic::manhattan ? x + y + z : std::sqrt(x*x + y*y + z*z));
}
float traversalCost(Int3 from, Int3 to, const QueryOptions& options, float voxelSize) {
    if (options.fixedTraversalCost > 0.0F) return options.fixedTraversalCost;
    return heuristicCost(from, to, Heuristic::euclidean, voxelSize);
}
bool same(Int3 lhs, Int3 rhs) noexcept { return lhs == rhs; }

Vec3 catmullRom(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, float t) {
    const float t2 = t * t;
    const float t3 = t2 * t;
    return (p1 * 2.0F + (p2 - p0) * t + (p0 * 2.0F - p1 * 5.0F + p2 * 4.0F - p3) * t2 +
            (-p0 + p1 * 3.0F - p2 * 3.0F + p3) * t3) * 0.5F;
}
} // namespace

PathResult Pathfinder::find(const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!start.finite() || !goal.finite() || options.maximumExpandedNodes == 0 ||
        options.heuristicWeight < 0.0F || !std::isfinite(options.heuristicWeight) ||
        options.agentRadius < 0.0F || !std::isfinite(options.agentRadius))
        return {PathStatus::invalidRequest, {}, "invalid path query"};

    const auto startVoxel = volume.closestFree(start, options.agentRadius, options.maximumExpandedNodes);
    const auto goalVoxel = volume.closestFree(goal, options.agentRadius, options.maximumExpandedNodes);
    if (!startVoxel || !goalVoxel) return {PathStatus::noPath, {}, "start or goal has no reachable free voxel"};
    const std::uint64_t revision = volume.revision();
    if (*startVoxel == *goalVoxel) {
        const auto requestedStartVoxel = volume.worldToVoxel(start);
        const auto requestedGoalVoxel = volume.worldToVoxel(goal);
        const Vec3 safeStart = requestedStartVoxel && *requestedStartVoxel == *startVoxel && volume.traversable(*startVoxel, options.agentRadius)
            ? start : volume.voxelCenter(*startVoxel);
        const Vec3 safeGoal = requestedGoalVoxel && *requestedGoalVoxel == *goalVoxel && volume.traversable(*goalVoxel, options.agentRadius)
            ? goal : volume.voxelCenter(*goalVoxel);
        Path path{{{safeStart, volume.id(), *startVoxel}, {safeGoal, volume.id(), *goalVoxel}}, distance(safeStart, safeGoal), 0, 0, revision};
        return {PathStatus::success, std::move(path), {}};
    }

    std::unordered_map<Int3, Record, Int3Hash> records;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueOrder> open;
    Record& startRecord = records[*startVoxel];
    startRecord.g = 0.0F;
    startRecord.parent = *startVoxel;
    startRecord.hasParent = true;
    open.push({heuristicCost(*startVoxel, *goalVoxel, options.heuristic, volume.voxelSize()) * options.heuristicWeight,
               0.0F, *startVoxel});
    Int3 best = *startVoxel;
    float bestHeuristic = heuristicCost(best, *goalVoxel, options.heuristic, volume.voxelSize());
    std::size_t expanded{};
    std::size_t losChecks{};
    bool reached{};

    while (!open.empty() && expanded < options.maximumExpandedNodes) {
        const QueueEntry entry = open.top(); open.pop();
        auto foundCurrent = records.find(entry.coordinate);
        if (foundCurrent == records.end() || foundCurrent->second.closed || entry.g > foundCurrent->second.g + 1.0e-5F) continue;
        Record& current = foundCurrent->second;

        if (options.algorithm == SearchAlgorithm::lazyThetaStar && current.hasParent && !same(current.parent, entry.coordinate)) {
            ++losChecks;
            if (!Raycaster::lineOfSight(volume, volume.voxelCenter(current.parent),
                                        volume.voxelCenter(entry.coordinate), options.agentRadius)) {
                float replacementCost = std::numeric_limits<float>::infinity();
                Int3 replacement{};
                for (const Int3 neighbour : volume.freeNeighbours(entry.coordinate, options.connectivity, options.agentRadius)) {
                    const auto candidate = records.find(neighbour);
                    if (candidate == records.end() || !candidate->second.closed) continue;
                    const float cost = candidate->second.g + traversalCost(neighbour, entry.coordinate, options, volume.voxelSize());
                    if (cost < replacementCost) { replacementCost = cost; replacement = neighbour; }
                }
                if (!std::isfinite(replacementCost)) continue;
                current.g = replacementCost;
                current.parent = replacement;
            }
        }

        current.closed = true;
        ++expanded;
        const float currentHeuristic = heuristicCost(entry.coordinate, *goalVoxel, options.heuristic, volume.voxelSize());
        if (currentHeuristic < bestHeuristic) { bestHeuristic = currentHeuristic; best = entry.coordinate; }
        if (entry.coordinate == *goalVoxel) { reached = true; best = entry.coordinate; break; }

        for (const Int3 neighbour : volume.freeNeighbours(entry.coordinate, options.connectivity, options.agentRadius)) {
            const Int3 offset = neighbour - entry.coordinate;
            const int changedAxes = (offset.x != 0) + (offset.y != 0) + (offset.z != 0);
            if (changedAxes > 1) {
                ++losChecks;
                if (!Raycaster::lineOfSight(volume, volume.voxelCenter(entry.coordinate),
                                            volume.voxelCenter(neighbour), options.agentRadius)) continue;
            }
            Record& next = records[neighbour];
            if (next.closed) continue;
            Int3 candidateParent = entry.coordinate;
            float candidateG = current.g + traversalCost(entry.coordinate, neighbour, options, volume.voxelSize());
            if (current.hasParent && !same(current.parent, entry.coordinate)) {
                bool useParent = options.algorithm == SearchAlgorithm::lazyThetaStar;
                if (options.algorithm == SearchAlgorithm::thetaStar) {
                    ++losChecks;
                    useParent = Raycaster::lineOfSight(volume, volume.voxelCenter(current.parent),
                                                       volume.voxelCenter(neighbour), options.agentRadius);
                }
                if (useParent) {
                    const auto parentRecord = records.find(current.parent);
                    if (parentRecord != records.end()) {
                        const float parentG = parentRecord->second.g +
                            traversalCost(current.parent, neighbour, options, volume.voxelSize());
                        if (parentG < candidateG || options.algorithm == SearchAlgorithm::lazyThetaStar) {
                            candidateG = parentG;
                            candidateParent = current.parent;
                        }
                    }
                }
            }
            if (candidateG + 1.0e-5F >= next.g) continue;
            next.g = candidateG;
            next.parent = candidateParent;
            next.hasParent = true;
            const float h = heuristicCost(neighbour, *goalVoxel, options.heuristic, volume.voxelSize());
            open.push({candidateG + options.heuristicWeight * h, candidateG, neighbour});
        }
        if (volume.revision() != revision) return {PathStatus::staleVolume, {}, "volume changed during search"};
    }

    const bool budgetExceeded = !reached && !open.empty() && expanded >= options.maximumExpandedNodes;
    if (!reached && !options.allowPartial)
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath, {},
                budgetExceeded ? "explicit expansion budget exhausted" : "open set exhausted"};
    if (!reached && best == *startVoxel)
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath, {}, "no progress toward goal"};

    std::vector<Int3> reversed;
    std::unordered_set<Int3, Int3Hash> chain;
    Int3 cursor = best;
    while (true) {
        if (!chain.insert(cursor).second) return {PathStatus::noPath, {}, "cycle detected during reconstruction"};
        reversed.push_back(cursor);
        if (cursor == *startVoxel) break;
        const auto record = records.find(cursor);
        if (record == records.end() || !record->second.hasParent)
            return {PathStatus::noPath, {}, "broken parent chain"};
        cursor = record->second.parent;
    }
    std::reverse(reversed.begin(), reversed.end());

    Path path;
    path.expandedNodes = expanded;
    path.lineOfSightChecks = losChecks;
    path.volumeRevision = revision;
    path.points.reserve(reversed.size() + 2);
    const auto requestedStartVoxel = volume.worldToVoxel(start);
    const Vec3 safeStart = requestedStartVoxel && *requestedStartVoxel == *startVoxel && volume.traversable(*startVoxel, options.agentRadius)
        ? start : volume.voxelCenter(*startVoxel);
    path.points.push_back({safeStart, volume.id(), *startVoxel});
    for (std::size_t index = 1; index + 1 < reversed.size(); ++index)
        path.points.push_back({volume.voxelCenter(reversed[index]), volume.id(), reversed[index]});
    const auto requestedGoalVoxel = volume.worldToVoxel(goal);
    const Vec3 endPosition = reached && requestedGoalVoxel && *requestedGoalVoxel == best && volume.traversable(best, options.agentRadius)
        ? goal : volume.voxelCenter(best);
    path.points.push_back({endPosition, volume.id(), best});
    path.cost = pathLength(path);
    if (options.shortcutPath) shortcut(path, volume, options.agentRadius);
    if (options.smoothingSubdivisions > 0) smooth(path, volume, options.smoothingSubdivisions, options.agentRadius);
    if (volume.revision() != revision) return {PathStatus::staleVolume, {}, "volume changed while finalizing path"};
    path.cost = pathLength(path);
    return {reached ? PathStatus::success : PathStatus::partial, std::move(path), reached ? "" : "partial path"};
}

float pathLength(const Path& path) noexcept {
    float total{};
    for (std::size_t index = 1; index < path.points.size(); ++index)
        total += distance(path.points[index - 1].position, path.points[index].position);
    return total;
}

void shortcut(Path& path, const Volume& volume, float agentRadius) {
    if (path.points.size() < 3) return;
    std::vector<PathPoint> reduced;
    reduced.push_back(path.points.front());
    std::size_t anchor{};
    while (anchor + 1 < path.points.size()) {
        std::size_t next = path.points.size() - 1;
        while (next > anchor + 1 && !Raycaster::lineOfSight(volume, path.points[anchor].position,
                                                            path.points[next].position, agentRadius)) --next;
        reduced.push_back(path.points[next]);
        anchor = next;
    }
    path.points = std::move(reduced);
    path.cost = pathLength(path);
}

void smooth(Path& path, const Volume& volume, std::uint32_t subdivisions, float agentRadius) {
    if (path.points.size() < 3 || subdivisions == 0) return;
    subdivisions = std::min<std::uint32_t>(subdivisions, 64);
    std::vector<PathPoint> candidate;
    candidate.push_back(path.points.front());
    for (std::size_t index = 0; index + 1 < path.points.size(); ++index) {
        const Vec3 p0 = index == 0 ? path.points[index].position : path.points[index - 1].position;
        const Vec3 p1 = path.points[index].position;
        const Vec3 p2 = path.points[index + 1].position;
        const Vec3 p3 = index + 2 < path.points.size() ? path.points[index + 2].position : p2;
        Vec3 previous = candidate.back().position;
        for (std::uint32_t step = 1; step <= subdivisions; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(subdivisions);
            const Vec3 point = catmullRom(p0, p1, p2, p3, t);
            const auto voxel = volume.worldToVoxel(point);
            if (!voxel || !volume.traversable(*voxel, agentRadius) ||
                !Raycaster::lineOfSight(volume, previous, point, agentRadius)) {
                candidate.push_back(path.points[index + 1]);
                previous = path.points[index + 1].position;
                break;
            }
            candidate.push_back({point, path.points[index + 1].volume, *voxel});
            previous = point;
        }
    }
    path.points = std::move(candidate);
    path.cost = pathLength(path);
}

} // namespace nav3d
