#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <cstdint>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/inspection_writer.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace beyond_the_stars {

NavigationInspection VolumeNavigationProvider::inspect(const InspectionSettings& settings) const {
    NavigationInspection result;
    result.domain = domain();
    result.supported = inspectionLayer(InspectionLayer::occupiedCells)
                       | inspectionLayer(InspectionLayer::partitions);
    if (!settings.valid()) {
        result.status = InspectionStatus::invalidRequest;
        return result;
    }
    if (!volume_)
        return result;
    const auto snapshot = volume_->immutableSnapshot();
    result.status = InspectionStatus::success;
    result.available = result.supported;
    result.source = snapshot->id();
    result.revision = snapshot->revision();
    inspection_detail::Writer writer(result, settings);
    if (writer.wants(InspectionLayer::partitions)) {
        const auto area = snapshot->volumeBounds();
        writer.box(InspectionLayer::partitions, area, result.source);
    }
    if (writer.wants(InspectionLayer::occupiedCells)) {
        const auto count = settings.maximumPrimitives - result.primitives.size();
        const auto voxels = snapshot->occupiedVoxels(count);
        if (snapshot->stats().occupiedVoxelCount > voxels.size())
            result.truncated |= inspectionLayer(InspectionLayer::occupiedCells);
        std::uint64_t reference{};
        for (const auto voxel : voxels) {
            const auto area = snapshot->voxelBounds(voxel);
            if (!writer.box(InspectionLayer::occupiedCells, area, ++reference))
                break;
        }
    }
    return result;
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
