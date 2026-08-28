#include <BeyondTheStars/Navigation/NavigationDataGenerator.h>
#include <BeyondTheStars/Navigation/Geometry/VoxelGridGeometry.h>
#include <BeyondTheStars/Navigation/Volume/VolumeMutation.h>
#include <BeyondTheStars/Navigation/TriBoxOverlap.h>
#include <BeyondTheStars/Navigation/Volume/VolumeState.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>

namespace beyond_the_stars {
namespace {

std::int32_t nextPowerOfTwo(std::int32_t value) {
    std::uint32_t result = 1;
    while (result < static_cast<std::uint32_t>(value)) result <<= 1U;
    return static_cast<std::int32_t>(result);
}

} // namespace

void TriangleSoup::forEachTriangle(const std::function<void(const Triangle&)>& visitor) const {
    for (const auto& triangle : triangles_) visitor(triangle);
}

NavigationDataGenerator::StagedBuildResult
NavigationDataGenerator::generateStaged(
    Aabb bounds, const GeometryProvider& geometry,
    BuildSettings fullResolutionSettings,
    float lowResolutionScale) const {
    StagedBuildResult result;
    if (!std::isfinite(lowResolutionScale) || lowResolutionScale <= 1.0F) {
        result.lowResolution = {
            {}, BuildError::invalidData,
            "low-resolution scale must be finite and greater than one"};
        return result;
    }
    BuildSettings lowResolutionSettings = fullResolutionSettings;
    lowResolutionSettings.voxelSize *= lowResolutionScale;
    lowResolutionSettings.obstaclePadding = std::max(
        lowResolutionSettings.obstaclePadding,
        fullResolutionSettings.obstaclePadding);
    result.lowResolution = Volume::build(
        bounds, geometry, lowResolutionSettings);
    if (!result.lowResolution) return result;
    result.fullResolution = Volume::build(
        bounds, geometry, fullResolutionSettings);
    return result;
}

BuildResult Volume::create(Aabb bounds, BuildSettings settings) {
    if (!bounds.valid() || bounds.size().x <= 0.0F || bounds.size().y <= 0.0F ||
        bounds.size().z <= 0.0F)
        return {{}, BuildError::invalidBounds, "volume bounds must be finite and non-empty"};
    if (!std::isfinite(settings.voxelSize) || settings.voxelSize <= 0.0F)
        return {{}, BuildError::invalidVoxelSize, "voxel size must be finite and positive"};
    if (!std::isfinite(settings.obstaclePadding) || settings.obstaclePadding < 0.0F)
        return {{}, BuildError::invalidData, "obstacle padding must be finite and non-negative"};
    if (settings.maximumPropagatedDistanceFieldVoxelCount != 0 &&
        (!std::isfinite(settings.maximumPropagatedDistance) ||
         settings.maximumPropagatedDistance <= 0.0F))
        return {{}, BuildError::invalidData,
                "propagated distance must be finite and positive"};
    const Vec3 size = bounds.size();
    const double requestedValue = std::ceil(static_cast<double>(
        std::max({size.x, size.y, size.z})) / static_cast<double>(settings.voxelSize));
    if (!std::isfinite(requestedValue) || requestedValue > 2'097'151.0)
        return {{}, BuildError::coordinateOverflow, "grid exceeds 21-bit spatial coordinates"};
    const auto requested = static_cast<std::int32_t>(requestedValue);
    const std::int32_t edge = std::max(4, nextPowerOfTwo(requested));
    if (edge <= 0 || edge > 2'097'151)
        return {{}, BuildError::coordinateOverflow, "grid exceeds 21-bit spatial coordinates"};
    const std::uint64_t count = static_cast<std::uint64_t>(edge) *
                                static_cast<std::uint64_t>(edge) *
                                static_cast<std::uint64_t>(edge);
    if (count > settings.maximumVoxelCount)
        return {{}, BuildError::gridTooLarge,
                "grid exceeds explicit maximumVoxelCount budget"};
    const float navSize = static_cast<float>(edge) * settings.voxelSize;
    const Vec3 center = bounds.center();
    const Vec3 half{navSize * 0.5F, navSize * 0.5F, navSize * 0.5F};
    auto volume = std::shared_ptr<Volume>(new Volume(
        bounds, {center - half, center + half}, settings.voxelSize,
        {edge, edge, edge}, settings.maximumPropagatedDistanceFieldVoxelCount,
        settings.maximumPropagatedDistance));
    detail::VolumeMutation::rebuildHierarchy(
        *volume->state_, volume->dimensions_);
    return {std::move(volume), BuildError::none, {}};
}

BuildResult Volume::empty(Aabb bounds, BuildSettings settings) {
    return create(bounds, settings);
}

BuildResult Volume::build(Aabb bounds, const GeometryProvider& geometry, BuildSettings settings) {
    BuildResult result = create(bounds, settings);
    if (!result) return result;
    auto& volume = *result.volume;
    geometry.forEachTriangle([&](const Triangle& triangle) {
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite()) return;
        const Aabb triangleBounds = triangle.bounds().expanded(settings.obstaclePadding);
        if (!triangleBounds.intersects(volume.navigationBounds_)) return;
        const Int3 first{
            detail::gridCoordinateIndex(
                triangleBounds.min.x, volume.navigationBounds_.min.x,
                volume.voxelSize_, volume.dimensions_.x),
            detail::gridCoordinateIndex(
                triangleBounds.min.y, volume.navigationBounds_.min.y,
                volume.voxelSize_, volume.dimensions_.y),
            detail::gridCoordinateIndex(
                triangleBounds.min.z, volume.navigationBounds_.min.z,
                volume.voxelSize_, volume.dimensions_.z)};
        const Int3 last{
            detail::gridCoordinateIndex(
                triangleBounds.max.x, volume.navigationBounds_.min.x,
                volume.voxelSize_, volume.dimensions_.x),
            detail::gridCoordinateIndex(
                triangleBounds.max.y, volume.navigationBounds_.min.y,
                volume.voxelSize_, volume.dimensions_.y),
            detail::gridCoordinateIndex(
                triangleBounds.max.z, volume.navigationBounds_.min.z,
                volume.voxelSize_, volume.dimensions_.z)};
        for (std::int32_t z = first.z; z <= last.z; ++z)
            for (std::int32_t y = first.y; y <= last.y; ++y)
                for (std::int32_t x = first.x; x <= last.x; ++x) {
                    const Int3 coordinate{x, y, z};
                    if (intersects(triangle,
                                   volume.voxelBounds(coordinate).expanded(settings.obstaclePadding)))
                        static_cast<void>(
                            volume.state_->occupied.insert(coordinate));
                }
    });
    {
        std::unique_lock lock(volume.mutex_);
        detail::VolumeMutation::rebuildDerived(
            *volume.state_, volume.dimensions_);
    }
    return result;
}

} // namespace beyond_the_stars
