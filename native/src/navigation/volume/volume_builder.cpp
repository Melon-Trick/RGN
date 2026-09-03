#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/geometry/triangle_box_intersection.h>
#include <beyond_the_stars/navigation/geometry/voxel_grid_geometry.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/navigation/volume/volume_builder.h>
#include <beyond_the_stars/navigation/volume/volume_mutation.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes Volume::State for direct occupied-set access.
#include <beyond_the_stars/navigation/volume/volume_state.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

namespace beyond_the_stars {
namespace {

std::int32_t nextPowerOfTwo(std::int32_t value) {
    std::uint32_t result = 1;
    while (result < static_cast<std::uint32_t>(value))
        result <<= 1U;
    return static_cast<std::int32_t>(result);
}

std::optional<Int3> partitionCounts(const Aabb& bounds,
                                    const PartitionedVolumeBuildSettings& settings) {
    if (!bounds.valid() || !settings.valid())
        return std::nullopt;
    if (!settings.enableAutomaticVolumePartitioning)
        return Int3{1, 1, 1};
    const Vec3 size = bounds.size();
    const auto count = [&](float length) -> std::optional<std::int32_t> {
        const double value = std::ceil(static_cast<double>(length)
                                       / static_cast<double>(settings.maximumVolumePartitionSize));
        if (!std::isfinite(value) || value < 1.0
            || value > static_cast<double>(settings.maximumSubVolumesPerAxis))
            return std::nullopt;
        return static_cast<std::int32_t>(value);
    };
    const auto x = count(size.x);
    const auto y = count(size.y);
    const auto z = count(size.z);
    if (!x || !y || !z)
        return std::nullopt;
    return Int3{*x, *y, *z};
}

} // namespace

StagedVolumeBuildResult VolumeBuilder::buildStaged(Aabb bounds,
                                                   const GeometryProvider& geometry,
                                                   VolumeBuildSettings fullResolutionSettings,
                                                   float lowResolutionScale) const {
    StagedVolumeBuildResult result;
    if (!std::isfinite(lowResolutionScale) || lowResolutionScale <= 1.0F) {
        result.lowResolution = {{},
                                BuildError::invalidData,
                                "low-resolution scale must be finite and greater than one"};
        return result;
    }
    VolumeBuildSettings lowResolutionSettings = fullResolutionSettings;
    lowResolutionSettings.voxelSize *= lowResolutionScale;
    lowResolutionSettings.obstaclePadding =
        std::max(lowResolutionSettings.obstaclePadding, fullResolutionSettings.obstaclePadding);
    result.lowResolution = Volume::build(bounds, geometry, lowResolutionSettings);
    if (!result.lowResolution)
        return result;
    result.fullResolution = Volume::build(bounds, geometry, fullResolutionSettings);
    return result;
}

BuildResult VolumeBuilder::build(Aabb bounds,
                                 const GeometryProvider& geometry,
                                 VolumeBuildSettings settings) const {
    return Volume::build(bounds, geometry, settings);
}

BuildResult VolumeBuilder::buildEmpty(Aabb bounds, VolumeBuildSettings settings) const {
    return Volume::empty(bounds, settings);
}

PartitionedVolumeBuildResult
VolumeBuilder::buildPartitioned(Aabb bounds,
                                const GeometryProvider& geometry,
                                const PartitionedVolumeBuildSettings& settings,
                                const std::string& labelPrefix) const {
    const auto counts = partitionCounts(bounds, settings);
    if (!counts)
        return {{},
                BuildError::invalidData,
                "invalid partition bounds/settings or partition budget exceeded"};
    const std::uint64_t total = static_cast<std::uint64_t>(counts->x)
                                * static_cast<std::uint64_t>(counts->y)
                                * static_cast<std::uint64_t>(counts->z);
    if (total > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        return {{}, BuildError::gridTooLarge, "partition count exceeds addressable memory"};

    PartitionedVolumeBuildResult result;
    result.partitions.reserve(static_cast<std::size_t>(total));
    const Vec3 size = bounds.size();
    const Vec3 step{size.x / static_cast<float>(counts->x),
                    size.y / static_cast<float>(counts->y),
                    size.z / static_cast<float>(counts->z)};
    std::size_t index{};
    for (std::int32_t z = 0; z < counts->z; ++z) {
        for (std::int32_t y = 0; y < counts->y; ++y) {
            for (std::int32_t x = 0; x < counts->x; ++x) {
                const Vec3 minimum = bounds.min
                                     + Vec3{step.x * static_cast<float>(x),
                                            step.y * static_cast<float>(y),
                                            step.z * static_cast<float>(z)};
                const Vec3 maximum{x + 1 == counts->x ? bounds.max.x : minimum.x + step.x,
                                   y + 1 == counts->y ? bounds.max.y : minimum.y + step.y,
                                   z + 1 == counts->z ? bounds.max.z : minimum.z + step.z};
                const Aabb partitionBounds{minimum, maximum};
                BuildResult built = build(partitionBounds, geometry, settings.volume);
                if (!built)
                    return {{}, built.error, std::move(built.message)};
                std::string label = labelPrefix.empty() ? std::to_string(index)
                                                        : labelPrefix + '-' + std::to_string(index);
                result.partitions.push_back(
                    {std::move(built.volume), partitionBounds, index, std::move(label)});
                ++index;
            }
        }
    }
    return result;
}

BuildResult Volume::create(Aabb bounds, VolumeBuildSettings settings) {
    if (!bounds.valid() || bounds.size().x <= 0.0F || bounds.size().y <= 0.0F
        || bounds.size().z <= 0.0F)
        return {{}, BuildError::invalidBounds, "volume bounds must be finite and non-empty"};
    if (!std::isfinite(settings.voxelSize) || settings.voxelSize <= 0.0F)
        return {{}, BuildError::invalidVoxelSize, "voxel size must be finite and positive"};
    if (!std::isfinite(settings.obstaclePadding) || settings.obstaclePadding < 0.0F)
        return {{}, BuildError::invalidData, "obstacle padding must be finite and non-negative"};
    if (settings.maximumPropagatedDistanceFieldVoxelCount != 0
        && (!std::isfinite(settings.maximumPropagatedDistance)
            || settings.maximumPropagatedDistance <= 0.0F))
        return {{}, BuildError::invalidData, "propagated distance must be finite and positive"};
    const Vec3 size = bounds.size();
    const double requestedValue = std::ceil(static_cast<double>(std::max({size.x, size.y, size.z}))
                                            / static_cast<double>(settings.voxelSize));
    if (!std::isfinite(requestedValue) || requestedValue > 2'097'151.0)
        return {{}, BuildError::coordinateOverflow, "grid exceeds 21-bit spatial coordinates"};
    const auto requested = static_cast<std::int32_t>(requestedValue);
    const std::int32_t edge = std::max(4, nextPowerOfTwo(requested));
    if (edge <= 0 || edge > 2'097'151)
        return {{}, BuildError::coordinateOverflow, "grid exceeds 21-bit spatial coordinates"};
    const std::uint64_t count = static_cast<std::uint64_t>(edge) * static_cast<std::uint64_t>(edge)
                                * static_cast<std::uint64_t>(edge);
    if (count > settings.maximumVoxelCount)
        return {{}, BuildError::gridTooLarge, "grid exceeds explicit maximumVoxelCount budget"};
    const float navSize = static_cast<float>(edge) * settings.voxelSize;
    const Vec3 center = bounds.center();
    const Vec3 half{navSize * 0.5F, navSize * 0.5F, navSize * 0.5F};
    auto volume =
        std::shared_ptr<Volume>(new Volume(bounds,
                                           {center - half, center + half},
                                           settings.voxelSize,
                                           {edge, edge, edge},
                                           settings.maximumPropagatedDistanceFieldVoxelCount,
                                           settings.maximumPropagatedDistance));
    detail::VolumeMutation::rebuildHierarchy(*volume->state_, volume->dimensions_);
    return {std::move(volume), BuildError::none, {}};
}

BuildResult Volume::empty(Aabb bounds, VolumeBuildSettings settings) {
    return create(bounds, settings);
}

BuildResult
Volume::build(Aabb bounds, const GeometryProvider& geometry, VolumeBuildSettings settings) {
    BuildResult result = create(bounds, settings);
    if (!result)
        return result;
    auto& volume = *result.volume;
    visitGeometryTriangles(geometry, [&](const Triangle& triangle) {
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            return;
        const Aabb triangleBounds = triangle.bounds().expanded(settings.obstaclePadding);
        if (!triangleBounds.intersects(volume.navigationBounds_))
            return;
        const Int3 first{detail::gridCoordinateIndex(triangleBounds.min.x,
                                                     volume.navigationBounds_.min.x,
                                                     volume.voxelSize_,
                                                     volume.dimensions_.x),
                         detail::gridCoordinateIndex(triangleBounds.min.y,
                                                     volume.navigationBounds_.min.y,
                                                     volume.voxelSize_,
                                                     volume.dimensions_.y),
                         detail::gridCoordinateIndex(triangleBounds.min.z,
                                                     volume.navigationBounds_.min.z,
                                                     volume.voxelSize_,
                                                     volume.dimensions_.z)};
        const Int3 last{detail::gridCoordinateIndex(triangleBounds.max.x,
                                                    volume.navigationBounds_.min.x,
                                                    volume.voxelSize_,
                                                    volume.dimensions_.x),
                        detail::gridCoordinateIndex(triangleBounds.max.y,
                                                    volume.navigationBounds_.min.y,
                                                    volume.voxelSize_,
                                                    volume.dimensions_.y),
                        detail::gridCoordinateIndex(triangleBounds.max.z,
                                                    volume.navigationBounds_.min.z,
                                                    volume.voxelSize_,
                                                    volume.dimensions_.z)};
        for (std::int32_t z = first.z; z <= last.z; ++z)
            for (std::int32_t y = first.y; y <= last.y; ++y)
                for (std::int32_t x = first.x; x <= last.x; ++x) {
                    const Int3 coordinate{x, y, z};
                    if (geometry_detail::intersects(
                            triangle,
                            volume.voxelBounds(coordinate).expanded(settings.obstaclePadding)))
                        static_cast<void>(volume.state_->occupied.insert(coordinate));
                }
    });
    {
        std::unique_lock lock(volume.mutex_);
        detail::VolumeMutation::rebuildDerived(*volume.state_, volume.dimensions_);
    }
    return result;
}

} // namespace beyond_the_stars
