#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_portals.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_portal.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {
namespace {

struct PreparedTile {
    const PortalTile* tile{};
    std::vector<GroundDebugPolygon> polygons;
};

struct SeamInterval {
    Vec3 first{};
    Vec3 last{};
    float minimum{};
    float maximum{};
};

struct Candidate {
    Vec3 entry{};
    Vec3 exit{};
    NavigationTransitionPortal portal;
};

auto coordinateKey(TileCoordinate coordinate) noexcept {
    return std::pair{coordinate.x, coordinate.y};
}

std::vector<PreparedTile> prepare(std::span<const PortalTile> tiles) {
    std::vector<PreparedTile> prepared;
    prepared.reserve(tiles.size());
    for (const PortalTile& tile : tiles) {
        PreparedTile item{&tile, {}};
        if (tile.provider)
            item.polygons = tile.provider->debugSnapshot().polygons;
        prepared.push_back(std::move(item));
    }
    std::ranges::sort(prepared, {}, [](const PreparedTile& item) {
        return coordinateKey(item.tile->coordinate);
    });
    return prepared;
}

float tangent(Vec3 point, bool xSeam) noexcept {
    return xSeam ? point.y : point.x;
}

Vec3 pointAt(const SeamInterval& interval, float value) noexcept {
    const float alpha = (value - interval.minimum) / (interval.maximum - interval.minimum);
    return interval.first + (interval.last - interval.first) * std::clamp(alpha, 0.0F, 1.0F);
}

std::vector<SeamInterval>
intervals(std::span<const GroundDebugPolygon> polygons, bool xSeam, float seam, float epsilon) {
    std::vector<SeamInterval> result;
    for (const GroundDebugPolygon& polygon : polygons) {
        if (polygon.vertexCount < 3)
            continue;
        SeamInterval interval;
        bool found = false;
        const auto append = [&](Vec3 point) {
            const float value = tangent(point, xSeam);
            if (!found || value < interval.minimum) {
                interval.minimum = value;
                interval.first = point;
            }
            if (!found || value > interval.maximum) {
                interval.maximum = value;
                interval.last = point;
            }
            found = true;
        };
        for (std::size_t index = 0; index < polygon.vertexCount; ++index) {
            const Vec3 start = polygon.vertices[index];
            const Vec3 end = polygon.vertices[(index + 1U) % polygon.vertexCount];
            const float startNormal = xSeam ? start.x : start.y;
            const float endNormal = xSeam ? end.x : end.y;
            if (std::abs(startNormal - seam) <= epsilon)
                append(start);
            // Strictly crossing edges complement the vertices already on the plane.
            if ((startNormal < seam && endNormal > seam)
                || (startNormal > seam && endNormal < seam)) {
                const float alpha = (seam - startNormal) / (endNormal - startNormal);
                append(start + (end - start) * alpha);
            }
        }
        // A point contact has no traversable aperture.
        if (found && interval.maximum - interval.minimum > epsilon)
            result.push_back(interval);
    }
    std::ranges::sort(result, [](const SeamInterval& left, const SeamInterval& right) {
        return std::tie(left.minimum, left.maximum, left.first.z, left.last.z)
               < std::tie(right.minimum, right.maximum, right.first.z, right.last.z);
    });
    return result;
}

bool clipHeight(const SeamInterval& first,
                const SeamInterval& second,
                float maximumClimb,
                float epsilon,
                float& minimum,
                float& maximum) {
    const float firstDifference = pointAt(first, minimum).z - pointAt(second, minimum).z;
    const float lastDifference = pointAt(first, maximum).z - pointAt(second, maximum).z;
    const float change = lastDifference - firstDifference;
    const float limit = maximumClimb + epsilon;
    if (std::abs(change) <= epsilon)
        return std::max(std::abs(firstDifference), std::abs(lastDifference)) <= limit;
    // Intersect the overlap with the interval satisfying |heightA(t)-heightB(t)| <= climb.
    const float rootA = (-limit - firstDifference) / change;
    const float rootB = (limit - firstDifference) / change;
    const float low = std::max(0.0F, std::min(rootA, rootB));
    const float high = std::min(1.0F, std::max(rootA, rootB));
    if (high <= low)
        return false;
    const float span = maximum - minimum;
    maximum = minimum + high * span;
    minimum += low * span;
    return maximum - minimum > epsilon;
}

std::vector<Candidate> candidates(const PreparedTile& first,
                                  const PreparedTile& second,
                                  bool xSeam,
                                  const GroundBuildSettings& settings) {
    // The caller visits only east/north neighbors, so the boundary belongs to the first tile.
    const float seam = xSeam ? first.tile->coreBounds.max.x : first.tile->coreBounds.max.y;
    const float epsilon =
        settings.cellSize * 1.0e-4F; // Numerical tolerance, not a crossing radius.
    const auto left = intervals(first.polygons, xSeam, seam, epsilon);
    const auto right = intervals(second.polygons, xSeam, seam, epsilon);
    std::vector<Candidate> result;
    for (const SeamInterval& a : left) {
        for (const SeamInterval& b : right) {
            if (b.minimum >= a.maximum - epsilon)
                break;
            float minimum = std::max(a.minimum, b.minimum);
            float maximum = std::min(a.maximum, b.maximum);
            if (maximum - minimum <= epsilon
                || !clipHeight(a, b, settings.maximumClimb, epsilon, minimum, maximum))
                continue;
            const float middle = minimum + (maximum - minimum) * 0.5F;
            const float leftCoordinate = xSeam ? maximum : minimum;
            const float rightCoordinate = xSeam ? minimum : maximum;
            NavigationTransitionPortal portal{
                {pointAt(a, leftCoordinate), pointAt(a, rightCoordinate)},
                {pointAt(b, leftCoordinate), pointAt(b, rightCoordinate)}};
            for (std::size_t side = 0; side < 2; ++side) {
                const float along = side == 0 ? leftCoordinate : rightCoordinate;
                portal.entry[side].x = xSeam ? seam : along;
                portal.entry[side].y = xSeam ? along : seam;
                portal.exit[side].x = portal.entry[side].x;
                portal.exit[side].y = portal.entry[side].y;
            }
            result.push_back({pointAt(a, middle), pointAt(b, middle), portal});
        }
    }
    std::ranges::sort(result, [](const Candidate& a, const Candidate& b) {
        return std::tie(a.entry.x, a.entry.y, a.entry.z, a.exit.x, a.exit.y, a.exit.z)
               < std::tie(b.entry.x, b.entry.y, b.entry.z, b.exit.x, b.exit.y, b.exit.z);
    });
    const auto duplicates = std::ranges::unique(result, [](const Candidate& a, const Candidate& b) {
        return a.entry == b.entry && a.exit == b.exit && a.portal == b.portal;
    });
    result.erase(duplicates.begin(), duplicates.end());
    return result;
}

bool project(const GroundNavigationProvider& provider,
             Vec3 point,
             const QueryOptions& options,
             float epsilon,
             Vec3& projected) {
    const PathResult result = provider.findPath(point, point, options);
    if (!result || result.path.points.empty())
        return false;
    projected = result.path.points.front().position;
    // A nearest polygon elsewhere is not evidence that this seam location is walkable.
    return projected.finite() && std::abs(projected.x - point.x) <= epsilon
           && std::abs(projected.y - point.y) <= epsilon;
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
    const auto prepared = prepare(tiles);
    QueryOptions options;
    options.search.maximumExpandedNodes = settings.maximumPathPolygons;
    const float epsilon = settings.cellSize * 1.0e-4F;
    for (const PreparedTile& first : prepared) {
        if (!first.tile->provider || !first.tile->provider->valid())
            continue;
        for (int axis = 0; axis < 2; ++axis) {
            TileCoordinate neighbor = first.tile->coordinate;
            auto& component = axis == 0 ? neighbor.x : neighbor.y;
            if (component == std::numeric_limits<std::int32_t>::max())
                continue;
            ++component;
            const auto second =
                std::lower_bound(prepared.begin(),
                                 prepared.end(),
                                 coordinateKey(neighbor),
                                 [](const PreparedTile& item, const auto& key) {
                                     return coordinateKey(item.tile->coordinate) < key;
                                 });
            if (second == prepared.end()
                || coordinateKey(second->tile->coordinate) != coordinateKey(neighbor)
                || !second->tile->provider || !second->tile->provider->valid())
                continue;
            for (const Candidate& candidate : candidates(first, *second, axis == 0, settings)) {
                Vec3 entry;
                Vec3 exit;
                if (!project(*first.tile->provider, candidate.entry, options, epsilon, entry)
                    || !project(*second->tile->provider, candidate.exit, options, epsilon, exit)
                    || std::abs(entry.z - candidate.entry.z) > settings.cellHeight + epsilon
                    || std::abs(exit.z - candidate.exit.z) > settings.cellHeight + epsilon
                    || std::abs(entry.z - exit.z) > settings.maximumClimb + epsilon)
                    continue;
                NavDomainTransition transition;
                transition.fromProvider = first.tile->providerId;
                transition.toProvider = second->tile->providerId;
                transition.entry = entry;
                transition.exit = exit;
                // Geometry contributes distance once in the planner; a seam adds no action cost.
                transition.portal = candidate.portal;
                transition.bidirectional = true;
                if (const auto identifier = planner.addTransition(std::move(transition)))
                    created.push_back(*identifier);
            }
        }
    }
    return created;
}

} // namespace beyond_the_stars::ground::streaming_detail
