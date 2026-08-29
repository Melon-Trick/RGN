#include <BeyondTheStars/NativeApi.h>

#include <BeyondTheStars/Navigation/Navigation.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <new>
#include <utility>

struct BtsNavigationVolume {
    std::shared_ptr<beyond_the_stars::Volume> value;
};

struct BtsNavigationPath {
    beyond_the_stars::Path value;
};

namespace {

beyond_the_stars::Vec3 convert(BtsVec3 value) noexcept {
    return {value.x, value.y, value.z};
}

BtsVec3 convert(beyond_the_stars::Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}

} // namespace

extern "C" {

std::uint32_t bts_native_api_version() { return 1; }

BtsNavigationStatus bts_navigation_volume_create_empty(
    BtsAabb bounds, float voxelSize, std::uint64_t maximumVoxels,
    BtsNavigationVolume** outputVolume) {
    if (!outputVolume) return BTS_NAVIGATION_INVALID_ARGUMENT;
    *outputVolume = nullptr;
    const beyond_the_stars::Aabb convertedBounds{
        convert(bounds.min), convert(bounds.max)};
    if (!convertedBounds.valid() || !std::isfinite(voxelSize) ||
        voxelSize <= 0.0F || maximumVoxels == 0)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    try {
        beyond_the_stars::VolumeBuildSettings settings;
        settings.voxelSize = voxelSize;
        settings.maximumVoxelCount = maximumVoxels;
        auto built = beyond_the_stars::Volume::empty(convertedBounds, settings);
        if (!built) return BTS_NAVIGATION_BUILD_FAILED;
        auto handle = std::make_unique<BtsNavigationVolume>();
        handle->value = std::move(built.volume);
        *outputVolume = handle.release();
        return BTS_NAVIGATION_SUCCESS;
    } catch (const std::bad_alloc&) {
        return BTS_NAVIGATION_OUT_OF_MEMORY;
    } catch (...) {
        return BTS_NAVIGATION_INTERNAL_ERROR;
    }
}

void bts_navigation_volume_destroy(BtsNavigationVolume* volume) {
    delete volume;
}

BtsNavigationStatus bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, std::int32_t x, std::int32_t y,
    std::int32_t z, int occupied) {
    if (!volume || !volume->value)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    try {
        const beyond_the_stars::Int3 coordinate{x, y, z};
        if (!volume->value->contains(coordinate))
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        static_cast<void>(volume->value->setOccupied(
            coordinate, occupied != 0));
        return BTS_NAVIGATION_SUCCESS;
    } catch (const std::bad_alloc&) {
        return BTS_NAVIGATION_OUT_OF_MEMORY;
    } catch (...) {
        return BTS_NAVIGATION_INTERNAL_ERROR;
    }
}

BtsNavigationStatus bts_navigation_find_path(
    const BtsNavigationVolume* volume, BtsVec3 start, BtsVec3 goal,
    float agentRadius, BtsNavigationPath** outputPath) {
    if (outputPath) *outputPath = nullptr;
    const beyond_the_stars::Vec3 convertedStart = convert(start);
    const beyond_the_stars::Vec3 convertedGoal = convert(goal);
    if (!volume || !volume->value || !outputPath ||
        !convertedStart.finite() || !convertedGoal.finite() ||
        !std::isfinite(agentRadius) || agentRadius < 0.0F)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    try {
        beyond_the_stars::QueryOptions options;
        options.traversal.agentRadius = agentRadius;
        auto result = beyond_the_stars::NavigationPathLibrary::findPath(
            *volume->value, convertedStart, convertedGoal, options);
        if (!result) return BTS_NAVIGATION_NO_PATH;
        auto handle = std::make_unique<BtsNavigationPath>();
        handle->value = std::move(result.path);
        *outputPath = handle.release();
        return BTS_NAVIGATION_SUCCESS;
    } catch (const std::bad_alloc&) {
        return BTS_NAVIGATION_OUT_OF_MEMORY;
    } catch (...) {
        return BTS_NAVIGATION_INTERNAL_ERROR;
    }
}

void bts_navigation_path_destroy(BtsNavigationPath* path) { delete path; }

std::size_t bts_navigation_path_point_count(const BtsNavigationPath* path) {
    return path ? path->value.points.size() : 0;
}

BtsNavigationStatus bts_navigation_path_point(
    const BtsNavigationPath* path, std::size_t index,
    BtsPathPoint* outputPoint) {
    if (!path || !outputPoint || index >= path->value.points.size())
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    const auto& point = path->value.points[index];
    *outputPoint = {convert(point.position), convert(point.direction),
                    convert(point.facingDirection), point.clearance,
                    point.recommendedSpeed};
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
