#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_portals.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {
namespace {

constexpr std::size_t maximumPortalsPerSeam = 2U;

struct PreparedTile {
    const PortalTile* tile{};
    std::vector<GroundDebugPolygon> polygons;
};

struct Candidate {
    Vec3 point{};
    float tangent{};
    float height{};
};

struct CandidateCluster {
    std::int64_t tangent{};
    std::int64_t height{};
    bool operator==(const CandidateCluster&) const noexcept = default;
};

struct CandidateClusterHash {
    std::size_t operator()(CandidateCluster cluster) const noexcept {
        const std::uint64_t first = static_cast<std::uint64_t>(cluster.tangent);
        const std::uint64_t second = static_cast<std::uint64_t>(cluster.height);
        const std::uint64_t mixed =
            first ^ (second + UINT64_C(0x9e3779b97f4a7c15) + (first << 6U) + (first >> 2U));
        return static_cast<std::size_t>(mixed ^ (mixed >> 32U));
    }
};

std::vector<PreparedTile> prepare(std::span<const PortalTile> tiles) {
    std::vector<PreparedTile> prepared;
    prepared.reserve(tiles.size());
    for (const PortalTile& tile : tiles) {
        PreparedTile item{&tile, {}};
        if (tile.provider)
            item.polygons = tile.provider->debugSnapshot().polygons;
        prepared.push_back(std::move(item));
    }
    return prepared;
}

bool adjacent(TileCoordinate first, TileCoordinate second) noexcept {
    const std::int64_t x = static_cast<std::int64_t>(first.x) - second.x;
    const std::int64_t y = static_cast<std::int64_t>(first.y) - second.y;
    return std::abs(x) + std::abs(y) == 1;
}

std::vector<Candidate> candidates(const PreparedTile& first,
                                  const PreparedTile& second,
                                  const GroundBuildSettings& settings) {
    const bool xSeam = first.tile->coordinate.x != second.tile->coordinate.x;
    const float seam = xSeam ? (first.tile->coordinate.x < second.tile->coordinate.x
                                    ? first.tile->coreBounds.max.x
                                    : second.tile->coreBounds.max.x)
                             : (first.tile->coordinate.y < second.tile->coordinate.y
                                    ? first.tile->coreBounds.max.y
                                    : second.tile->coreBounds.max.y);
    const float seamBand = std::max({1.0F, settings.cellSize * 4.0F, settings.agentRadius * 2.0F});
    const float tangentSpacing = std::max(1.0F, settings.agentRadius * 2.0F);
    const float heightSpacing = std::max(0.5F, settings.maximumClimb + settings.cellHeight);
    std::unordered_set<CandidateCluster, CandidateClusterHash> clusters;
    std::vector<Candidate> result;
    const auto append = [&](Vec3 point) {
        const float tangent = xSeam ? point.y : point.x;
        const CandidateCluster cluster{
            static_cast<std::int64_t>(std::floor(tangent / tangentSpacing)),
            static_cast<std::int64_t>(std::floor(point.z / heightSpacing))};
        if (clusters.insert(cluster).second)
            result.push_back({point, tangent, point.z});
    };
    const auto collect = [&](std::span<const GroundDebugPolygon> polygons) {
        constexpr float seamEpsilon = 1.0e-4F;
        for (const GroundDebugPolygon& polygon : polygons) {
            if (polygon.vertexCount < 3)
                continue;
            std::vector<Vec3> intersections;
            intersections.reserve(2);
            Vec3 closest = polygon.vertices[0];
            float closestDistance = std::abs((xSeam ? closest.x : closest.y) - seam);
            for (std::size_t index = 0; index < polygon.vertexCount; ++index) {
                const Vec3 edgeStart = polygon.vertices[index];
                const Vec3 edgeEnd = polygon.vertices[(index + 1U) % polygon.vertexCount];
                const float firstNormal = xSeam ? edgeStart.x : edgeStart.y;
                const float secondNormal = xSeam ? edgeEnd.x : edgeEnd.y;
                const float firstDistance = std::abs(firstNormal - seam);
                if (firstDistance < closestDistance) {
                    closest = edgeStart;
                    closestDistance = firstDistance;
                }
                const float normalDelta = secondNormal - firstNormal;
                if (std::abs(normalDelta) <= seamEpsilon) {
                    if (firstDistance <= seamEpsilon)
                        intersections.push_back(edgeStart);
                    continue;
                }
                const float alpha = (seam - firstNormal) / normalDelta;
                if (alpha >= -seamEpsilon && alpha <= 1.0F + seamEpsilon)
                    intersections.push_back(
                        edgeStart + (edgeEnd - edgeStart) * std::clamp(alpha, 0.0F, 1.0F));
            }
            if (!intersections.empty()) {
                Vec3 midpoint;
                for (const Vec3 point : intersections)
                    midpoint += point;
                append(midpoint / static_cast<float>(intersections.size()));
            } else if (closestDistance <= seamBand) {
                append(closest);
            }
        }
    };
    collect(first.polygons);
    collect(second.polygons);
    std::ranges::sort(result, [](const Candidate& left, const Candidate& right) {
        return std::tie(left.tangent, left.height, left.point.x, left.point.y)
               < std::tie(right.tangent, right.height, right.point.x, right.point.y);
    });
    if (result.size() <= maximumPortalsPerSeam)
        return result;
    std::vector<Candidate> sampled;
    sampled.reserve(maximumPortalsPerSeam);
    for (std::size_t index = 0; index < maximumPortalsPerSeam; ++index) {
        const std::size_t source = index * (result.size() - 1U) / (maximumPortalsPerSeam - 1U);
        sampled.push_back(result[source]);
    }
    return sampled;
}

bool project(const GroundNavigationProvider& provider,
             Vec3 point,
             const QueryOptions& options,
             Vec3& projected) {
    const PathResult result = provider.findPath(point, point, options);
    if (!result || result.path.points.empty())
        return false;
    projected = result.path.points.front().position;
    return projected.finite();
}

} // namespace

std::vector<NavTransitionId>
rebuildPortalTopology(MultiDomainPlanner& planner,
                      std::span<const PortalTile> tiles,
                      std::span<const NavTransitionId> previousTransitions,
                      const GroundBuildSettings& settings) {
    for (const NavTransitionId transition : previousTransitions)
        static_cast<void>(planner.removeTransition(transition));
    std::vector<NavTransitionId> created;
    if (!settings.valid())
        return created;
    const std::vector<PreparedTile> prepared = prepare(tiles);
    QueryOptions options;
    options.search.maximumExpandedNodes = settings.maximumPathPolygons;
    const float projectionTolerance =
        std::max({1.0F, settings.agentRadius * 4.0F, settings.cellSize * 8.0F});
    for (std::size_t firstIndex = 0; firstIndex < prepared.size(); ++firstIndex) {
        const PreparedTile& first = prepared[firstIndex];
        if (!first.tile->provider || !first.tile->provider->valid())
            continue;
        for (std::size_t secondIndex = firstIndex + 1U; secondIndex < prepared.size();
             ++secondIndex) {
            const PreparedTile& second = prepared[secondIndex];
            if (!second.tile->provider || !second.tile->provider->valid()
                || !adjacent(first.tile->coordinate, second.tile->coordinate))
                continue;
            for (const Candidate& candidate : candidates(first, second, settings)) {
                Vec3 entry;
                Vec3 exit;
                if (!project(*first.tile->provider, candidate.point, options, entry)
                    || !project(*second.tile->provider, candidate.point, options, exit)
                    || distance(entry, exit) > projectionTolerance)
                    continue;
                NavDomainTransition transition;
                transition.fromProvider = first.tile->providerId;
                transition.toProvider = second.tile->providerId;
                transition.entry = entry;
                transition.exit = exit;
                transition.traversalCost = distance(entry, exit);
                transition.bidirectional = true;
                const auto identifier = planner.addTransition(std::move(transition));
                if (identifier)
                    created.push_back(*identifier);
            }
        }
    }
    return created;
}

} // namespace beyond_the_stars::ground::streaming_detail
