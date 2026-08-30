#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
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

template <typename Structure>
bool validStructure(const Structure* value) noexcept {
    return value && value->struct_size >= sizeof(Structure)
           && value->struct_version == BTS_NATIVE_STRUCT_VERSION_1;
}

std::optional<beyond_the_stars::SearchAlgorithm>
convertAlgorithm(BtsNavigationSearchAlgorithm algorithm) noexcept {
    using beyond_the_stars::SearchAlgorithm;
    switch (algorithm) {
        case BTS_NAVIGATION_SEARCH_A_STAR:
            return SearchAlgorithm::aStar;
        case BTS_NAVIGATION_SEARCH_THETA_STAR:
            return SearchAlgorithm::thetaStar;
        case BTS_NAVIGATION_SEARCH_LAZY_THETA_STAR:
            return SearchAlgorithm::lazyThetaStar;
        case BTS_NAVIGATION_SEARCH_KINEMATIC_A_STAR:
            return SearchAlgorithm::kinematicAStar;
        default:
            return std::nullopt;
    }
}

BtsPathPoint convert(const beyond_the_stars::PathPoint& point) noexcept {
    return {convert(point.position),
            convert(point.direction),
            convert(point.facingDirection),
            point.clearance,
            point.recommendedSpeed};
}

} // namespace

extern "C" {

std::uint32_t bts_native_api_version() {
    return BTS_NATIVE_API_VERSION_MAJOR;
}

BtsNavigationStatus bts_native_get_version(BtsNativeVersionInfo* version_info) {
    if (!validStructure(version_info))
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    version_info->api_major = BTS_NATIVE_API_VERSION_MAJOR;
    version_info->api_minor = BTS_NATIVE_API_VERSION_MINOR;
    version_info->api_patch = BTS_NATIVE_API_VERSION_PATCH;
    version_info->capabilities = BTS_NATIVE_CAPABILITY_VOLUME_QUERY
                                 | BTS_NATIVE_CAPABILITY_CLEARANCE
                                 | BTS_NATIVE_CAPABILITY_KINEMATIC_QUERY;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus bts_navigation_volume_create(const BtsNavigationVolumeCreateInfo* create_info,
                                                 BtsNavigationVolume** output_volume) {
    if (!output_volume)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    *output_volume = nullptr;
    if (!validStructure(create_info))
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    const beyond_the_stars::Aabb convertedBounds{convert(create_info->bounds.min),
                                                 convert(create_info->bounds.max)};
    if (!convertedBounds.valid() || !std::isfinite(create_info->voxel_size)
        || create_info->voxel_size <= 0.0F || create_info->maximum_voxels == 0
        || (create_info->maximum_distance_field_voxels != 0
            && (!std::isfinite(create_info->maximum_propagated_distance)
                || create_info->maximum_propagated_distance <= 0.0F)))
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    try {
        beyond_the_stars::VolumeBuildSettings settings;
        settings.voxelSize = create_info->voxel_size;
        settings.maximumVoxelCount = create_info->maximum_voxels;
        settings.maximumPropagatedDistanceFieldVoxelCount =
            create_info->maximum_distance_field_voxels;
        settings.maximumPropagatedDistance = create_info->maximum_propagated_distance;
        auto built = beyond_the_stars::Volume::empty(convertedBounds, settings);
        if (!built)
            return BTS_NAVIGATION_BUILD_FAILED;
        auto handle = std::make_unique<BtsNavigationVolume>();
        handle->value = std::move(built.volume);
        *output_volume = handle.release();
        return BTS_NAVIGATION_SUCCESS;
    } catch (const std::bad_alloc&) {
        return BTS_NAVIGATION_OUT_OF_MEMORY;
    } catch (...) {
        return BTS_NAVIGATION_INTERNAL_ERROR;
    }
}

BtsNavigationStatus bts_navigation_volume_create_empty(BtsAabb bounds,
                                                       float voxel_size,
                                                       std::uint64_t maximum_voxels,
                                                       BtsNavigationVolume** output_volume) {
    BtsNavigationVolumeCreateInfo create_info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    create_info.bounds = bounds;
    create_info.voxel_size = voxel_size;
    create_info.maximum_voxels = maximum_voxels;
    return bts_navigation_volume_create(&create_info, output_volume);
}

void bts_navigation_volume_destroy(BtsNavigationVolume* volume) {
    delete volume;
}

BtsNavigationStatus bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, std::int32_t x, std::int32_t y, std::int32_t z, int occupied) {
    if (!volume || !volume->value)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    try {
        const beyond_the_stars::Int3 coordinate{x, y, z};
        if (!volume->value->contains(coordinate))
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        static_cast<void>(volume->value->setOccupied(coordinate, occupied != 0));
        return BTS_NAVIGATION_SUCCESS;
    } catch (const std::bad_alloc&) {
        return BTS_NAVIGATION_OUT_OF_MEMORY;
    } catch (...) {
        return BTS_NAVIGATION_INTERNAL_ERROR;
    }
}

BtsNavigationStatus bts_navigation_find_path(const BtsNavigationVolume* volume,
                                             BtsVec3 start,
                                             BtsVec3 goal,
                                             float agent_radius,
                                             BtsNavigationPath** output_path) {
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = start;
    query.goal = goal;
    query.agent_radius = agent_radius;
    return bts_navigation_path_find(volume, &query, output_path);
}

BtsNavigationStatus bts_navigation_path_find(const BtsNavigationVolume* volume,
                                             const BtsNavigationPathQuery* query,
                                             BtsNavigationPath** output_path) {
    if (output_path)
        *output_path = nullptr;
    if (!volume || !volume->value || !output_path || !validStructure(query)
        || query->maximum_expanded_nodes == 0
        || query->maximum_expanded_nodes
               > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    const beyond_the_stars::Vec3 convertedStart = convert(query->start);
    const beyond_the_stars::Vec3 convertedGoal = convert(query->goal);
    const auto algorithm = convertAlgorithm(query->algorithm);
    if (!convertedStart.finite() || !convertedGoal.finite() || !std::isfinite(query->agent_radius)
        || query->agent_radius < 0.0F || !algorithm)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    try {
        beyond_the_stars::QueryOptions options;
        options.traversal.agentRadius = query->agent_radius;
        options.search.algorithm = *algorithm;
        options.search.maximumExpandedNodes =
            static_cast<std::size_t>(query->maximum_expanded_nodes);
        auto result = beyond_the_stars::NavigationPlanner::findPath(
            *volume->value, convertedStart, convertedGoal, options);
        if (!result)
            return BTS_NAVIGATION_NO_PATH;
        auto handle = std::make_unique<BtsNavigationPath>();
        handle->value = std::move(result.path);
        *output_path = handle.release();
        return BTS_NAVIGATION_SUCCESS;
    } catch (const std::bad_alloc&) {
        return BTS_NAVIGATION_OUT_OF_MEMORY;
    } catch (...) {
        return BTS_NAVIGATION_INTERNAL_ERROR;
    }
}

void bts_navigation_path_destroy(BtsNavigationPath* path) {
    delete path;
}

std::size_t bts_navigation_path_point_count(const BtsNavigationPath* path) {
    return path ? path->value.points.size() : 0;
}

BtsNavigationStatus bts_navigation_path_point(const BtsNavigationPath* path,
                                              std::size_t index,
                                              BtsPathPoint* output_point) {
    if (!output_point)
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    BtsNavigationPathPointInfo pointInfo = BTS_NAVIGATION_PATH_POINT_INFO_INIT;
    const BtsNavigationStatus status = bts_navigation_path_get_point(path, index, &pointInfo);
    if (status == BTS_NAVIGATION_SUCCESS)
        *output_point = pointInfo.point;
    return status;
}

BtsNavigationStatus bts_navigation_path_get_point(const BtsNavigationPath* path,
                                                  std::size_t index,
                                                  BtsNavigationPathPointInfo* output_point) {
    if (!path || !validStructure(output_point) || index >= path->value.points.size())
        return BTS_NAVIGATION_INVALID_ARGUMENT;
    output_point->point = convert(path->value.points[index]);
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
