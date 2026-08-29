#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>

#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>

namespace beyond_the_stars {

VolumeNavigationProvider::VolumeNavigationProvider(
    std::shared_ptr<const Volume> volume)
    : volume_(std::move(volume)) {}

NavDomain VolumeNavigationProvider::domain() const noexcept {
    return navigation_domains::volume;
}

bool VolumeNavigationProvider::valid() const noexcept {
    return volume_ != nullptr;
}

Aabb VolumeNavigationProvider::bounds() const noexcept {
    return volume_ ? volume_->volumeBounds() : Aabb{};
}

PathResult VolumeNavigationProvider::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!volume_)
        return {PathStatus::invalidRequest, {}, "volume provider has no volume"};
    return NavigationPlanner::findPath(*volume_, start, goal, options);
}

} // namespace beyond_the_stars
