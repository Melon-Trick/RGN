#pragma once
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <cmath>
#include <cstddef>
namespace beyond_the_stars::ffi_detail {
/// Caller validates the legacy prefix before invoking this prefix-safe value decoder.
[[nodiscard]] inline VolumeBuildSettings
volumeBuildSettings(const BtsNavigationVolumeCreateInfo& value) {
    VolumeBuildSettings result;
    result.voxelSize = value.voxel_size;
    result.maximumVoxelCount = value.maximum_voxels;
    result.maximumPropagatedDistanceFieldVoxelCount = value.maximum_distance_field_voxels;
    result.maximumPropagatedDistance = value.maximum_propagated_distance;
    if (hasField(&value,
                 offsetof(BtsNavigationVolumeCreateInfo, obstacle_padding),
                 sizeof(value.obstacle_padding)))
        result.obstaclePadding = value.obstacle_padding;
    return result;
}
[[nodiscard]] inline bool validVolumeExtension(const BtsNavigationVolumeCreateInfo& value) {
    return !hasField(&value,
                     offsetof(BtsNavigationVolumeCreateInfo, obstacle_padding),
                     sizeof(value.obstacle_padding))
           || (value.reserved == 0 && std::isfinite(value.obstacle_padding)
               && value.obstacle_padding >= 0);
}
} // namespace beyond_the_stars::ffi_detail
