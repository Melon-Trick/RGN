#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars {
namespace {

class DeterministicRandom final {
public:
    explicit DeterministicRandom(std::uint64_t seed)
        : state_(seed == 0 ? 0x9E3779B97F4A7C15ULL : seed) {}

    float unit() noexcept {
        state_ ^= state_ >> 12U;
        state_ ^= state_ << 25U;
        state_ ^= state_ >> 27U;
        const std::uint64_t value = state_ * 0x2545F4914F6CDD1DULL;
        return static_cast<float>(value >> 40U) / static_cast<float>(std::uint64_t{1} << 24U);
    }

private:
    std::uint64_t state_;
};

Vec3 randomPoint(DeterministicRandom& random, const Aabb& region) noexcept {
    const Vec3 size = region.size();
    return region.min
           + Vec3{size.x * random.unit(), size.y * random.unit(), size.z * random.unit()};
}

} // namespace

bool NavigationSpatialQuerySettings::valid() const noexcept {
    return std::isfinite(agentRadius) && agentRadius >= 0.0F
           && std::isfinite(maximumProjectionDistance) && maximumProjectionDistance >= 0.0F
           && maximumVisitedVoxels > 0 && randomAttemptBudget > 0;
}

bool NavigationSpatialQuery::navigable(const Volume& volume, Vec3 point, float agentRadius) {
    if (!point.finite() || !std::isfinite(agentRadius) || agentRadius < 0.0F)
        return false;
    const auto voxel = volume.worldToVoxel(point);
    return voxel && volume.traversable(*voxel, agentRadius);
}

std::optional<NavigationProjection> NavigationSpatialQuery::project(
    const Volume& volume, Vec3 point, const NavigationSpatialQuerySettings& settings) {
    if (!point.finite() || !settings.valid())
        return std::nullopt;
    const auto voxel = volume.closestFree(
        point, settings.agentRadius, settings.maximumVisitedVoxels, settings.scratch);
    if (!voxel)
        return std::nullopt;
    const Vec3 position = volume.voxelCenter(*voxel);
    const float selectedDistance = distance(point, position);
    if (selectedDistance > settings.maximumProjectionDistance)
        return std::nullopt;
    return NavigationProjection{position, *voxel, selectedDistance};
}

std::vector<std::optional<NavigationProjection>>
NavigationSpatialQuery::projectBatch(const Volume& volume,
                                     std::span<const Vec3> points,
                                     const NavigationSpatialQuerySettings& settings) {
    std::vector<std::optional<NavigationProjection>> result;
    result.reserve(points.size());
    for (const Vec3 point : points)
        result.push_back(project(volume, point, settings));
    return result;
}

std::vector<bool> NavigationSpatialQuery::navigableBatch(const Volume& volume,
                                                         std::span<const Vec3> points,
                                                         float agentRadius) {
    std::vector<bool> result;
    result.reserve(points.size());
    for (const Vec3 point : points)
        result.push_back(navigable(volume, point, agentRadius));
    return result;
}

std::vector<Vec3>
NavigationSpatialQuery::randomNavigable(const Volume& volume,
                                        Aabb region,
                                        std::size_t count,
                                        const NavigationSpatialQuerySettings& settings) {
    std::vector<Vec3> result;
    if (!region.valid() || !settings.valid() || count == 0)
        return result;
    result.reserve(count);
    DeterministicRandom random(settings.randomSeed);
    for (std::size_t attempt = 0; attempt < settings.randomAttemptBudget && result.size() < count;
         ++attempt) {
        const auto candidate = project(volume, randomPoint(random, region), settings);
        if (!candidate || !region.contains(candidate->position))
            continue;
        const bool duplicate = std::ranges::any_of(result, [&candidate, &volume](Vec3 selected) {
            return distanceSquared(selected, candidate->position)
                   < volume.voxelSize() * volume.voxelSize() * 0.25F;
        });
        if (!duplicate)
            result.push_back(candidate->position);
    }
    return result;
}

} // namespace beyond_the_stars
