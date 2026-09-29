#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/plugins/plugin_path_query.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/native_volume_settings.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_create(
    const BtsNavigationVolumeCreateInfo* createInfo, BtsNavigationVolume** outputVolume) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputVolume)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output volume is null");
    *outputVolume = nullptr;
    if (!validStructure(createInfo, volumeCreateInfoSize) || !validVolumeExtension(*createInfo))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume create structure");
    const Aabb bounds{convert(createInfo->bounds.min), convert(createInfo->bounds.max)};
    if (!bounds.valid() || !std::isfinite(createInfo->voxel_size) || createInfo->voxel_size <= 0.0F
        || createInfo->maximum_voxels == 0
        || (createInfo->maximum_distance_field_voxels != 0
            && (!std::isfinite(createInfo->maximum_propagated_distance)
                || createInfo->maximum_propagated_distance <= 0.0F)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume settings");
    return protect([&]() -> BtsNavigationStatus {
        const auto settings = volumeBuildSettings(*createInfo);
        auto built = Volume::empty(bounds, settings);
        if (!built)
            return fail(BTS_NAVIGATION_BUILD_FAILED, "volume build failed");
        auto volume = std::make_unique<BtsNavigationVolume>();
        volume->value = std::move(built.volume);
        *outputVolume = volume.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_create_empty(
    BtsAabb bounds, float voxelSize, uint64_t maximumVoxels, BtsNavigationVolume** outputVolume) {
    BtsNavigationVolumeCreateInfo createInfo = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    createInfo.bounds = bounds;
    createInfo.voxel_size = voxelSize;
    createInfo.maximum_voxels = maximumVoxels;
    return bts_navigation_volume_create(&createInfo, outputVolume);
}

void BTS_NATIVE_CALL bts_navigation_volume_destroy(BtsNavigationVolume* volume) {
    delete volume;
}

uint64_t BTS_NATIVE_CALL bts_navigation_volume_id(const BtsNavigationVolume* volume) {
    return volume && volume->value ? volume->value->id() : 0;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_set_occupied(
    BtsNavigationVolume* volume, int32_t x, int32_t y, int32_t z, int occupied) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume handle");
    return protect([&]() -> BtsNavigationStatus {
        const Int3 coordinate{x, y, z};
        if (!volume->value->contains(coordinate))
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "voxel is outside the volume");
        static_cast<void>(volume->value->setOccupied(coordinate, occupied != 0));
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_volume_replace_occupied(BtsNavigationVolume* volume,
                                       const BtsAabb* area,
                                       const BtsInt3* occupiedCoordinates,
                                       uint64_t occupiedCount,
                                       uint64_t* outputChangedCount) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (outputChangedCount)
        *outputChangedCount = 0;
    if (!volume || !volume->value || !area || !outputChangedCount
        || (occupiedCount != 0 && !occupiedCoordinates)
        || occupiedCount > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occupancy replacement");

    const Aabb replacementArea{convert(area->min), convert(area->max)};
    if (!replacementArea.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid occupancy replacement area");

    return protect([&]() -> BtsNavigationStatus {
        std::vector<Int3> coordinates;
        coordinates.reserve(static_cast<std::size_t>(occupiedCount));
        for (uint64_t index = 0; index < occupiedCount; ++index) {
            const BtsInt3 source = occupiedCoordinates[index];
            const Int3 coordinate{source.x, source.y, source.z};
            if (!volume->value->contains(coordinate)
                || !replacementArea.intersects(volume->value->voxelBounds(coordinate)))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "replacement coordinate is outside its volume area");
            coordinates.push_back(coordinate);
        }
        std::sort(coordinates.begin(), coordinates.end(), [](Int3 lhs, Int3 rhs) {
            if (lhs.z != rhs.z)
                return lhs.z < rhs.z;
            if (lhs.y != rhs.y)
                return lhs.y < rhs.y;
            return lhs.x < rhs.x;
        });
        if (std::adjacent_find(coordinates.begin(), coordinates.end()) != coordinates.end())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "replacement coordinates must be unique");
        *outputChangedCount = volume->value->replaceOccupied(replacementArea, coordinates);
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // extern "C"
