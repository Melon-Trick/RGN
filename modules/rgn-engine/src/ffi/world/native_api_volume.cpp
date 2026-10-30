#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/plugins/plugin_path_query.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/native_volume_settings.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/volume/volume.h>
#include <rgn/world/volume/volume_build_settings.h>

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
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_create(
    const RgnNavigationVolumeCreateInfo* createInfo, RgnNavigationVolume** outputVolume) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!outputVolume)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output volume is null");
    *outputVolume = nullptr;
    if (!validStructure(createInfo, volumeCreateInfoSize) || !validVolumeExtension(*createInfo))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid volume create structure");
    const Aabb bounds{convert(createInfo->bounds.min), convert(createInfo->bounds.max)};
    if (!bounds.valid() || !std::isfinite(createInfo->voxel_size) || createInfo->voxel_size <= 0.0F
        || createInfo->maximum_voxels == 0
        || (createInfo->maximum_distance_field_voxels != 0
            && (!std::isfinite(createInfo->maximum_propagated_distance)
                || createInfo->maximum_propagated_distance <= 0.0F)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid volume settings");
    return protect([&]() -> RgnNavigationStatus {
        const auto settings = volumeBuildSettings(*createInfo);
        auto built = Volume::empty(bounds, settings);
        if (!built)
            return fail(RGN_NAVIGATION_BUILD_FAILED, "volume build failed");
        auto volume = std::make_unique<RgnNavigationVolume>();
        volume->value = std::move(built.volume);
        *outputVolume = volume.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_create_empty(
    RgnAabb bounds, float voxelSize, uint64_t maximumVoxels, RgnNavigationVolume** outputVolume) {
    RgnNavigationVolumeCreateInfo createInfo = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    createInfo.bounds = bounds;
    createInfo.voxel_size = voxelSize;
    createInfo.maximum_voxels = maximumVoxels;
    return rgn_navigation_volume_create(&createInfo, outputVolume);
}

void RGN_NATIVE_CALL rgn_navigation_volume_destroy(RgnNavigationVolume* volume) {
    delete volume;
}

uint64_t RGN_NATIVE_CALL rgn_navigation_volume_id(const RgnNavigationVolume* volume) {
    return volume && volume->value ? volume->value->id() : 0;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_set_occupied(
    RgnNavigationVolume* volume, int32_t x, int32_t y, int32_t z, int occupied) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!volume || !volume->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid volume handle");
    return protect([&]() -> RgnNavigationStatus {
        const Int3 coordinate{x, y, z};
        if (!volume->value->contains(coordinate))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "voxel is outside the volume");
        static_cast<void>(volume->value->setOccupied(coordinate, occupied != 0));
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_volume_replace_occupied(RgnNavigationVolume* volume,
                                       const RgnAabb* area,
                                       const RgnInt3* occupiedCoordinates,
                                       uint64_t occupiedCount,
                                       uint64_t* outputChangedCount) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (outputChangedCount)
        *outputChangedCount = 0;
    if (!volume || !volume->value || !area || !outputChangedCount
        || (occupiedCount != 0 && !occupiedCoordinates)
        || occupiedCount > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occupancy replacement");

    const Aabb replacementArea{convert(area->min), convert(area->max)};
    if (!replacementArea.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid occupancy replacement area");

    return protect([&]() -> RgnNavigationStatus {
        std::vector<Int3> coordinates;
        coordinates.reserve(static_cast<std::size_t>(occupiedCount));
        for (uint64_t index = 0; index < occupiedCount; ++index) {
            const RgnInt3 source = occupiedCoordinates[index];
            const Int3 coordinate{source.x, source.y, source.z};
            if (!volume->value->contains(coordinate)
                || !replacementArea.intersects(volume->value->voxelBounds(coordinate)))
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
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
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "replacement coordinates must be unique");
        *outputChangedCount = volume->value->replaceOccupied(replacementArea, coordinates);
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // extern "C"
