#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/geometry_provider.h>
#include <rgn/world/volume/volume.h>
#include <rgn/world/volume/volume_build_region.h>
#include <rgn/world/volume/volume_build_settings.h>
#include <rgn/world/volume/volume_builder.h>

#include <string>
#include <utility>

namespace rgn {

VolumeBuildRegion::VolumeBuildRegion(Aabb bounds,
                                     PartitionedVolumeBuildSettings settings,
                                     std::string label)
    : bounds_(bounds), settings_(settings), label_(std::move(label)) {}

bool VolumeBuildRegion::valid() const noexcept {
    const Vec3 size = bounds_.size();
    return enabled_ && bounds_.valid() && size.x > 0.0F && size.y > 0.0F && size.z > 0.0F
           && settings_.valid();
}

PartitionedVolumeBuildResult VolumeBuildRegion::build(const GeometryProvider& geometry) const {
    if (!valid())
        return {{}, BuildError::invalidData, "invalid or disabled volume build region"};
    return VolumeBuilder{}.buildPartitioned(bounds_, geometry, settings_, label_);
}

} // namespace rgn
