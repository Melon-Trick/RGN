#include <rgn/engine/plugins/plugin_geometry_conversion.h>
#include <rgn/engine/plugins/plugin_volume_view.h>
#include <rgn/native_api.h>
#include <rgn/plugin_api.h>
#include <rgn/world/volume/volume.h>

#include <cmath>
#include <cstdint>
namespace rgn::plugin_detail {
namespace {
int32_t volumeContains(void* context, RgnPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    return volume && volume->contains(convert(coordinate)) ? 1 : 0;
}

int32_t volumeOccupied(void* context, RgnPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    if (!volume || !volume->contains(convert(coordinate)))
        return 1;
    try {
        return volume->occupied(convert(coordinate)) ? 1 : 0;
    } catch (...) {
        return 1;
    }
}

float volumeClearance(void* context, RgnPluginInt3 coordinate, float maximumDistance) {
    const auto* volume = static_cast<const Volume*>(context);
    if (!volume || !std::isfinite(maximumDistance) || maximumDistance <= 0.0F)
        return 0.0F;
    try {
        return volume->clearance(convert(coordinate), maximumDistance);
    } catch (...) {
        return 0.0F;
    }
}

RgnVec3 volumeVoxelCenter(void* context, RgnPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    return volume ? convert(volume->voxelCenter(convert(coordinate))) : RgnVec3{};
}

} // namespace
RgnPluginVolumeView makeVolumeView(const Volume& volume) {
    return {sizeof(RgnPluginVolumeView),
            RGN_PLUGIN_STRUCT_VERSION_1,
            const_cast<Volume*>(&volume),
            convert(volume.navigationBounds()),
            convert(volume.dimensions()),
            volume.voxelSize(),
            volume.revision(),
            &volumeContains,
            &volumeOccupied,
            &volumeClearance,
            &volumeVoxelCenter};
}

} // namespace rgn::plugin_detail
