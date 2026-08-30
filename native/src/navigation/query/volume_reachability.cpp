#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/voxel_grid_geometry.h>
#include <beyond_the_stars/navigation/query/volume_reachability.h>
#include <beyond_the_stars/navigation/query/volume_traversal_query.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <queue>
#include <span>
#include <unordered_set>

namespace beyond_the_stars::detail {
namespace {

std::optional<std::uint64_t> voxelCount(Int3 dimensions) noexcept {
    if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)
        return std::nullopt;
    const auto x = static_cast<std::uint64_t>(dimensions.x);
    const auto y = static_cast<std::uint64_t>(dimensions.y);
    const auto z = static_cast<std::uint64_t>(dimensions.z);
    if (x > std::numeric_limits<std::uint64_t>::max() / y
        || x * y > std::numeric_limits<std::uint64_t>::max() / z)
        return std::nullopt;
    return x * y * z;
}

} // namespace

VolumeReachabilityAnalysis VolumeReachability::analyze(std::span<const Vec3> seeds,
                                                       float agentRadius,
                                                       std::size_t maximumVisitedVoxels,
                                                       const VolumeTraversalQuery& query) {
    VolumeReachabilityAnalysis result;
    if (seeds.empty() || !std::isfinite(agentRadius) || agentRadius < 0.0F
        || maximumVisitedVoxels == 0)
        return result;
    const auto totalVoxels = voxelCount(query.dimensions());
    if (!totalVoxels)
        return result;
    if (*totalVoxels > maximumVisitedVoxels) {
        result.status = ReachabilityPruneStatus::budgetExceeded;
        return result;
    }

    std::queue<Int3> pending;
    std::unordered_set<Int3, Int3Hash> reachable;
    for (const Vec3 seed : seeds) {
        if (!seed.finite())
            return result;
        const auto coordinate = query.worldToVoxel(seed);
        if (coordinate && query.traversable(*coordinate, agentRadius)
            && reachable.insert(*coordinate).second)
            pending.push(*coordinate);
    }
    if (pending.empty()) {
        result.status = ReachabilityPruneStatus::noValidSeed;
        return result;
    }

    while (!pending.empty()) {
        const Int3 current = pending.front();
        pending.pop();
        for (const Int3 offset : cardinalVoxelDirections) {
            const Int3 next = current + offset;
            if (reachable.contains(next) || !query.traversable(next, agentRadius))
                continue;
            reachable.insert(next);
            pending.push(next);
        }
    }

    result.reachableVoxelCount = reachable.size();
    const Int3 dimensions = query.dimensions();
    for (std::int32_t z = 0; z < dimensions.z; ++z)
        for (std::int32_t y = 0; y < dimensions.y; ++y)
            for (std::int32_t x = 0; x < dimensions.x; ++x) {
                const Int3 coordinate{x, y, z};
                if (!query.occupied(coordinate) && !reachable.contains(coordinate))
                    result.prunedCoordinates.push_back(coordinate);
            }
    result.status = ReachabilityPruneStatus::success;
    return result;
}

} // namespace beyond_the_stars::detail
