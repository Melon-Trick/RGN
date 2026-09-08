#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_generator.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_surface.h>
#include <beyond_the_stars/navigation/ground/topology/ground_tile_coordinate.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/topology/navigation_transition_portal.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

namespace beyond_the_stars::ground::portal_detail {
namespace {

struct PreparedTile {
    const PortalTile* tile{};
    std::shared_ptr<const NavigationCorridorSnapshot> surface;
    std::vector<std::array<Vec3, 2>> traversals;
};

struct SeamInterval {
    std::uint64_t cell{};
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
        PreparedTile item{&tile, {}, {}};
        if (tile.provider) {
            item.surface = SurfaceAccess::capture(*tile.provider);
            item.traversals = SurfaceAccess::traversals(*tile.provider);
        }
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
intervals(const NavigationCorridorSnapshot& surface, bool xSeam, float seam, float epsilon) {
    std::vector<SeamInterval> result;
    for (const auto& cell : surface.cells) {
        for (std::size_t triangleIndex = cell.firstTriangle;
             triangleIndex < cell.firstTriangle + cell.triangleCount;
             ++triangleIndex) {
            const auto& triangle = surface.triangles[triangleIndex];
            SeamInterval interval;
            interval.cell = cell.reference;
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
            for (std::size_t index = 0; index < triangle.size(); ++index) {
                const Vec3 start = surface.vertices[triangle[index]];
                const Vec3 end = surface.vertices[triangle[(index + 1U) % triangle.size()]];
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
    }
    // Detail triangulation must not split a flat polygon's aperture into competing graph edges.
    // Merge only exactly collinear, touching/overlapping intervals in the SAME navigable cell.
    // Different cells, height kinks and positive gaps retain separate evidence.
    const auto lineKey = [](const SeamInterval& interval) {
        const double slope =
            (static_cast<double>(interval.last.z) - static_cast<double>(interval.first.z))
            / (static_cast<double>(interval.maximum) - static_cast<double>(interval.minimum));
        const double intercept =
            static_cast<double>(interval.first.z) - slope * static_cast<double>(interval.minimum);
        return std::tuple{interval.cell, slope, intercept};
    };
    std::ranges::sort(result, [&](const SeamInterval& left, const SeamInterval& right) {
        return std::tuple{lineKey(left), left.minimum, left.maximum}
               < std::tuple{lineKey(right), right.minimum, right.maximum};
    });
    std::size_t count{};
    for (const auto& interval : result) {
        if (count != 0 && lineKey(result[count - 1]) == lineKey(interval)
            && interval.minimum <= result[count - 1].maximum) {
            if (interval.maximum > result[count - 1].maximum) {
                result[count - 1].maximum = interval.maximum;
                result[count - 1].last = interval.last;
            }
        } else {
            result[count++] = interval;
        }
    }
    result.resize(count);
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
    const auto left = intervals(*first.surface, xSeam, seam, epsilon);
    const auto right = intervals(*second.surface, xSeam, seam, epsilon);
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

std::vector<PortalConnection> generatePortals(std::span<const PortalTile> tiles,
                                              const GroundBuildSettings& settings) {
    std::vector<PortalConnection> created;
    if (!settings.valid())
        return created;
    const auto prepared = prepare(tiles);
    QueryOptions options;
    options.search.maximumExpandedNodes = settings.maximumPathPolygons;
    const float epsilon = settings.cellSize * 1.0e-4F;
    for (const PreparedTile& first : prepared) {
        if (!first.tile->providerId || !first.tile->provider || !first.tile->provider->valid())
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
                || !second->tile->providerId || !second->tile->provider
                || !second->tile->provider->valid())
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
                created.push_back({first.tile->providerId,
                                   second->tile->providerId,
                                   entry,
                                   exit,
                                   candidate.portal});
            }
            // Transfer at a shared point in the overlap, before or after an existing action.
            // The provider still executes the selected link with its exact identity/direction.
            const float seam =
                axis == 0 ? first.tile->coreBounds.max.x : first.tile->coreBounds.max.y;
            std::vector<Vec3> anchors;
            for (const auto* owner : {&first, &*second}) {
                for (const auto& link : owner->traversals) {
                    const float a = axis == 0 ? link[0].x : link[0].y;
                    const float b = axis == 0 ? link[1].x : link[1].y;
                    if (a != b && ((a <= seam && b >= seam) || (a >= seam && b <= seam))) {
                        anchors.push_back(link[0]);
                        anchors.push_back(link[1]);
                    }
                }
            }
            std::ranges::sort(anchors, [](Vec3 a, Vec3 b) {
                return std::tie(a.x, a.y, a.z) < std::tie(b.x, b.y, b.z);
            });
            anchors.erase(std::unique(anchors.begin(), anchors.end()), anchors.end());
            for (const Vec3 point : anchors) {
                Vec3 entry;
                Vec3 exit;
                if (!project(*first.tile->provider, point, options, epsilon, entry)
                    || !project(*second->tile->provider, point, options, epsilon, exit)
                    || std::abs(entry.z - point.z) > epsilon
                    || std::abs(exit.z - point.z) > epsilon)
                    continue;
                created.push_back(
                    {first.tile->providerId, second->tile->providerId, point, point, std::nullopt});
            }
        }
    }
    return created;
}

} // namespace beyond_the_stars::ground::portal_detail
