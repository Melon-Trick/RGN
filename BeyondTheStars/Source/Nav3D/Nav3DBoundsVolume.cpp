#include <BeyondTheStars/Nav3D/Nav3DBoundsVolume.h>

#include <utility>

namespace beyond_the_stars {

Nav3DBoundsVolume::Nav3DBoundsVolume(
    Aabb bounds, Nav3DSettings settings, std::string label)
    : bounds_(bounds), settings_(settings), label_(std::move(label)) {}

bool Nav3DBoundsVolume::valid() const noexcept {
    const Vec3 size = bounds_.size();
    return enabled_ && bounds_.valid() && size.x > 0.0F && size.y > 0.0F &&
           size.z > 0.0F && settings_.valid();
}

PartitionedGenerationResult Nav3DBoundsVolume::generate(
    const GeometryProvider& geometry) const {
    if (!valid())
        return {{}, BuildError::invalidData, "invalid or disabled Nav3D bounds volume"};
    return Nav3DVolumeNavigationData::generatePartitions(bounds_, geometry, settings_);
}

} // namespace beyond_the_stars
