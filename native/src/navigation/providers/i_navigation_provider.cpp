#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace beyond_the_stars {

std::shared_ptr<const TrajectoryConstraint>
INavigationProvider::captureMotionConstraint(const Path&) const {
    return {};
}

std::shared_ptr<const TrajectoryConstraint>
VolumeNavigationProvider::captureMotionConstraint(const Path& path) const {
    if (!volume_ || path.empty())
        return {};
    auto snapshot = volume_->immutableSnapshot();
    const auto id = snapshot->id();
    const auto revision = snapshot->revision();
    const bool matched = std::ranges::any_of(path.volumeRevisions, [&](const auto& stamp) {
        return stamp.volume == id && stamp.revision == revision;
    });
    if (!matched
        || std::ranges::any_of(
            path.volumeRevisions,
            [&](const auto& stamp) { return stamp.volume == id && stamp.revision != revision; })
        || std::ranges::any_of(path.points, [&](const auto& point) { return point.volume != id; }))
        return {};
    return std::make_shared<VolumeTrajectoryConstraint>(std::move(snapshot));
}

PathEstimate
INavigationProvider::estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    PathResult result = findPath(start, goal, options);
    const float cost = result.path.cost;
    const Vec3 endpoint = result.path.points.empty() ? start : result.path.points.back().position;
    return {result.status, cost, endpoint, std::move(result.path), std::move(result.message)};
}

VolumeNavigationProvider::VolumeNavigationProvider(std::shared_ptr<const Volume> volume)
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

PathResult
VolumeNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!volume_)
        return {PathStatus::invalidRequest, {}, "volume provider has no volume"};
    return NavigationPlanner::findPath(*volume_, start, goal, options);
}

} // namespace beyond_the_stars
