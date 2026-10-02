#pragma once
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#include <rgn/world/volume/volume_build_settings.h>

#include <cmath>
#include <cstddef>
namespace rgn::ffi_detail {
/// Caller validates the legacy prefix before invoking this prefix-safe value decoder.
[[nodiscard]] inline VolumeBuildSettings
volumeBuildSettings(const RgnNavigationVolumeCreateInfo& value) {
    VolumeBuildSettings result;
    result.voxelSize = value.voxel_size;
    result.maximumVoxelCount = value.maximum_voxels;
    result.maximumPropagatedDistanceFieldVoxelCount = value.maximum_distance_field_voxels;
    result.maximumPropagatedDistance = value.maximum_propagated_distance;
    if (hasField(&value,
                 offsetof(RgnNavigationVolumeCreateInfo, obstacle_padding),
                 sizeof(value.obstacle_padding)))
        result.obstaclePadding = value.obstacle_padding;
    return result;
}
[[nodiscard]] inline bool validVolumeExtension(const RgnNavigationVolumeCreateInfo& value) {
    return !hasField(&value,
                     offsetof(RgnNavigationVolumeCreateInfo, obstacle_padding),
                     sizeof(value.obstacle_padding))
           || (value.reserved == 0 && std::isfinite(value.obstacle_padding)
               && value.obstacle_padding >= 0);
}
} // namespace rgn::ffi_detail
