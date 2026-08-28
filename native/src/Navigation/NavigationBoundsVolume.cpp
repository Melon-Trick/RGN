#include <BeyondTheStars/Navigation/NavigationBoundsVolume.h>

#include <utility>

namespace beyond_the_stars {

NavigationBoundsVolume::NavigationBoundsVolume(
    Aabb bounds, NavigationSettings settings, std::string label)
    : bounds_(bounds), settings_(settings), label_(std::move(label)) {}

bool NavigationBoundsVolume::valid() const noexcept {
    const Vec3 size = bounds_.size();
    return enabled_ && bounds_.valid() && size.x > 0.0F && size.y > 0.0F &&
           size.z > 0.0F && settings_.valid();
}

PartitionedGenerationResult NavigationBoundsVolume::generate(
    const GeometryProvider& geometry) const {
    if (!valid())
        return {{}, BuildError::invalidData, "invalid or disabled Navigation bounds volume"};
    return NavigationVolumeNavigationData::generatePartitions(bounds_, geometry, settings_);
}

} // namespace beyond_the_stars
