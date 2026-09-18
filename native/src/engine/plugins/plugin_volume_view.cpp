#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/plugins/plugin_volume_view.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <cmath>
#include <cstdint>
namespace beyond_the_stars::plugin_detail {
namespace {
int32_t volumeContains(void* context, BtsPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    return volume && volume->contains(convert(coordinate)) ? 1 : 0;
}

int32_t volumeOccupied(void* context, BtsPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    if (!volume || !volume->contains(convert(coordinate)))
        return 1;
    try {
        return volume->occupied(convert(coordinate)) ? 1 : 0;
    } catch (...) {
        return 1;
    }
}

float volumeClearance(void* context, BtsPluginInt3 coordinate, float maximumDistance) {
    const auto* volume = static_cast<const Volume*>(context);
    if (!volume || !std::isfinite(maximumDistance) || maximumDistance <= 0.0F)
        return 0.0F;
    try {
        return volume->clearance(convert(coordinate), maximumDistance);
    } catch (...) {
        return 0.0F;
    }
}

BtsVec3 volumeVoxelCenter(void* context, BtsPluginInt3 coordinate) {
    const auto* volume = static_cast<const Volume*>(context);
    return volume ? convert(volume->voxelCenter(convert(coordinate))) : BtsVec3{};
}

} // namespace
BtsPluginVolumeView makeVolumeView(const Volume& volume) {
    return {sizeof(BtsPluginVolumeView),
            BTS_PLUGIN_STRUCT_VERSION_1,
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

} // namespace beyond_the_stars::plugin_detail
