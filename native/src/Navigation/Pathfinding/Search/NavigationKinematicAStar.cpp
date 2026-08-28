#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationKinematicAStar.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/PathQueryEngine.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/HierarchyCorridor.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/PathQuery.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchCost.h>
#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>
#include <BeyondTheStars/Navigation/Runtime/NavigationDiagnostics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace beyond_the_stars::pathfinding_detail {
namespace {

struct KinematicKey {
    Int3 coordinate{};
    std::uint8_t heading{};
    constexpr bool operator==(const KinematicKey&) const noexcept = default;
};

struct KinematicKeyHash {
    std::size_t operator()(const KinematicKey& key) const noexcept {
        const std::size_t coordinate = Int3Hash{}(key.coordinate);
        return coordinate ^ (static_cast<std::size_t>(key.heading) +
                             0x9e3779b97f4a7c15ULL + (coordinate << 6U) +
                             (coordinate >> 2U));
    }
};

struct KinematicRecord {
    float cost{std::numeric_limits<float>::infinity()};
    KinematicKey parent{};
    bool hasParent{};
    bool closed{};
};

struct KinematicQueueEntry {
    float estimate{};
    float cost{};
    KinematicKey key{};
};

struct KinematicQueueOrder {
    bool operator()(const KinematicQueueEntry& lhs,
                    const KinematicQueueEntry& rhs) const noexcept {
        if (lhs.estimate != rhs.estimate) return lhs.estimate > rhs.estimate;
        return lhs.cost < rhs.cost;
    }
};

const std::array<Int3, 26>& directions() {
    static const std::array<Int3, 26> value = [] {
        std::array<Int3, 26> result{};
        std::size_t index{};
        for (std::int32_t z = -1; z <= 1; ++z)
            for (std::int32_t y = -1; y <= 1; ++y)
                for (std::int32_t x = -1; x <= 1; ++x)
                    if (x != 0 || y != 0 || z != 0)
                        result[index++] = {x, y, z};
        return result;
    }();
    return value;
}

Vec3 directionVector(Int3 direction) noexcept {
    return Vec3{static_cast<float>(direction.x), static_cast<float>(direction.y),
                static_cast<float>(direction.z)}.normalized();
}

std::uint8_t closestHeading(Vec3 direction) noexcept {
    direction = direction.normalized();
    std::uint8_t best{};
    float bestAlignment = -std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < directions().size(); ++index) {
        const float alignment = dot(direction, directionVector(directions()[index]));
        if (alignment > bestAlignment) {
            bestAlignment = alignment;
            best = static_cast<std::uint8_t>(index);
        }
    }
    return best;
}

std::uint8_t headingForOffset(Int3 offset) noexcept {
    for (std::size_t index = 0; index < directions().size(); ++index)
        if (directions()[index] == offset) return static_cast<std::uint8_t>(index);
    return 0;
}

} // namespace

PathResult runKinematicAStar(const PreparedPathQuery& request) {
    using KinematicRecords =
        std::unordered_map<KinematicKey, KinematicRecord, KinematicKeyHash>;
    using Pending = std::priority_queue<KinematicQueueEntry,
                                        std::vector<KinematicQueueEntry>,
                                        KinematicQueueOrder>;
    const KinematicKey start{request.start,
                             closestHeading(request.options.initialDirection)};
    KinematicKey best = start;
    float bestHeuristic = estimateCost(request, request.start, request.goal);
    KinematicRecords records;
    Pending pending;
    records[start] = {0.0F, start, true, false};
    pending.push({bestHeuristic * request.options.heuristicWeight, 0.0F, start});
    std::size_t expanded{};
    bool reached{};

    while (!pending.empty() && expanded < request.options.maximumExpandedNodes) {
        if (const auto stop = queryInterruption(request.options)) return *stop;
        const KinematicQueueEntry entry = pending.top();
        pending.pop();
        auto found = records.find(entry.key);
        if (found == records.end() || found->second.closed ||
            entry.cost > found->second.cost + 1.0e-5F) continue;
        found->second.closed = true;
        ++expanded;
        if (request.options.observer)
            request.options.observer->expanded(
                request.volume.id(), entry.key.coordinate, entry.cost);
        const float remaining = estimateCost(
            request, entry.key.coordinate, request.goal);
        if (remaining < bestHeuristic) {
            bestHeuristic = remaining;
            best = entry.key;
        }
        if (entry.key.coordinate == request.goal) {
            const float goalAngle = std::acos(std::clamp(
                dot(directionVector(directions()[entry.key.heading]),
                    request.options.goalDirection.normalized()),
                -1.0F, 1.0F));
            if (!request.options.requireGoalDirection ||
                goalAngle <= request.options.goalDirectionToleranceRadians) {
                best = entry.key;
                reached = true;
                break;
            }
        }

        const Vec3 facing = directionVector(directions()[entry.key.heading]);
        for (const Int3 neighbour : request.volume.freeNeighbours(
                 entry.key.coordinate, request.options.connectivity,
                 request.options.agentRadius)) {
            if (!withinHierarchyCorridor(request, neighbour)) continue;
            if (request.options.queryFilter &&
                !request.options.queryFilter->allow(
                    request.volume, entry.key.coordinate, neighbour))
                continue;
            const Int3 offset = neighbour - entry.key.coordinate;
            const std::uint8_t movementHeading = headingForOffset(offset);
            const Vec3 movement = directionVector(offset);
            const float pitch = std::asin(std::clamp(
                std::abs(movement.z), 0.0F, 1.0F));
            if (pitch > request.options.maximumPitchRadians + 1.0e-5F)
                continue;
            const float stepDistance = distance(
                request.volume.voxelCenter(entry.key.coordinate),
                request.volume.voxelCenter(neighbour));
            const float alignment = std::clamp(dot(facing, movement), -1.0F, 1.0F);
            const float forwardAngle = std::acos(alignment);
            const float reverseAngle = std::acos(-alignment);
            const float radiusTurn = request.options.minimumTurningRadius > 0.0F
                ? stepDistance / request.options.minimumTurningRadius
                : 3.14159265358979323846F;
            const float maximumTurn = std::min(
                radiusTurn,
                request.options.maximumKinematicTurnRadiansPerStep);
            const bool forward = forwardAngle <= maximumTurn + 1.0e-5F;
            const bool reverse = !forward && request.options.allowReverse &&
                                 reverseAngle <= maximumTurn + 1.0e-5F;
            if (!forward && !reverse) continue;
            const auto segment = NavigationPathPostProcessor::evaluateSegment(
                request.volume,
                request.volume.voxelCenter(entry.key.coordinate),
                request.volume.voxelCenter(neighbour), request.options);
            if (!segment.valid) continue;

            const std::uint8_t nextHeading = reverse
                ? headingForOffset({-offset.x, -offset.y, -offset.z})
                : movementHeading;
            const KinematicKey next{neighbour, nextHeading};
            const float turnPenalty = 1.0F +
                0.25F * (forward ? forwardAngle : reverseAngle);
            const float directionPenalty =
                reverse ? request.options.reverseCostMultiplier : 1.0F;
            const float verticalPenalty = 1.0F +
                (request.options.verticalMovementCostMultiplier - 1.0F) *
                    std::abs(movement.z);
            const float candidate = found->second.cost +
                transitionCost(request, entry.key.coordinate, neighbour) *
                    turnPenalty * directionPenalty * verticalPenalty;
            KinematicRecord& nextRecord = records[next];
            if (nextRecord.closed || candidate + 1.0e-5F >= nextRecord.cost)
                continue;
            nextRecord.cost = candidate;
            nextRecord.parent = entry.key;
            nextRecord.hasParent = true;
            const float estimate = candidate + request.options.heuristicWeight *
                estimateCost(request, neighbour, request.goal);
            pending.push({estimate, candidate, next});
        }
        if (request.volume.revision() != request.revision)
            return {PathStatus::staleVolume, {},
                    "volume changed during kinematic A* search"};
    }

    const bool budgetExceeded = !reached && !pending.empty() &&
                                expanded >= request.options.maximumExpandedNodes;
    if (!reached && !request.options.allowPartial)
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath,
                {}, budgetExceeded ? "kinematic expansion budget exhausted"
                                   : "kinematic state lattice exhausted"};
    if (!reached && best == start)
        return {PathStatus::noPath, {}, "kinematic search made no progress"};

    std::vector<KinematicKey> reversed;
    std::unordered_set<KinematicKey, KinematicKeyHash> chain;
    for (KinematicKey cursor = best;;) {
        if (!chain.insert(cursor).second)
            return {PathStatus::noPath, {}, "cycle in kinematic path"};
        reversed.push_back(cursor);
        if (cursor == start) break;
        const auto record = records.find(cursor);
        if (record == records.end() || !record->second.hasParent)
            return {PathStatus::noPath, {}, "broken kinematic parent chain"};
        cursor = record->second.parent;
    }
    std::reverse(reversed.begin(), reversed.end());

    Path path;
    path.expandedNodes = expanded;
    path.volumeRevision = request.revision;
    path.volumeRevisions = {{request.volume.id(), request.revision}};
    path.cost = records.at(best).cost;
    if (request.corridor) {
        path.hierarchyLayer = request.corridor->layer;
        path.hierarchyExpandedNodes = request.corridor->expandedNodes;
    }
    path.points.reserve(reversed.size());
    for (const KinematicKey key : reversed) {
        PathPoint point{request.volume.voxelCenter(key.coordinate),
                        request.volume.id(), key.coordinate};
        point.facingDirection = directionVector(directions()[key.heading]);
        path.points.push_back(point);
    }
    QueryOptions postProcess = request.options;
    postProcess.shortcutPath = false;
    postProcess.smoothingSubdivisions = 0;
    if (!NavigationPathPostProcessor::process(path, request.volume, postProcess))
        return {PathStatus::noPath, {},
                "kinematic trajectory validation failed"};
    for (std::size_t index = 0; index < path.points.size(); ++index)
        path.points[index].facingDirection =
            directionVector(directions()[reversed[index].heading]);
    path.cost = records.at(best).cost;
    return {reached ? PathStatus::success : PathStatus::partial,
            std::move(path), reached ? "" : "partial kinematic path"};
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {

PathResult NavigationKinematicAStar::find(
    const Volume& volume, Vec3 start, Vec3 goal,
    const QueryOptions& options) const {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, SearchAlgorithm::kinematicAStar);
}

} // namespace beyond_the_stars
