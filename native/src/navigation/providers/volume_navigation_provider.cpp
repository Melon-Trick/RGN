#include <beyond_the_stars/navigation/foundation/inspection_writer.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/volume_query_capabilities.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {

QueryCapabilities VolumeNavigationProvider::queryCapabilities() const noexcept {
    return navigation_detail::volumeQueryCapabilities();
}

NavigationInspection VolumeNavigationProvider::inspect(const InspectionSettings& settings) const {
    NavigationInspection result;
    result.domain = domain();
    result.supported = inspectionLayer(InspectionLayer::occupiedCells)
                       | inspectionLayer(InspectionLayer::partitions)
                       | inspectionLayer(InspectionLayer::regions);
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
    // Traverse the native hierarchy in deterministic octant order. Empty nodes are
    // maximal free regions; occupied branches descend to fine occupied cells only.
    const bool regions = writer.wants(InspectionLayer::regions);
    const bool occupied = writer.wants(InspectionLayer::occupiedCells);
    if (regions || occupied) {
        const auto dimensions = snapshot->dimensions();
        const auto extent =
            static_cast<unsigned>(std::max({dimensions.x, dimensions.y, dimensions.z}));
        const auto level = static_cast<unsigned>(std::bit_width(extent - 1U));
        std::uint32_t region{};
        const auto visit =
            [&](auto&& self, Int3 minimum, unsigned depth, std::uint64_t reference) -> bool {
            if (!snapshot->contains(minimum))
                return true;
            if (!writer.work(settings.layers))
                return false;
            const auto scale = static_cast<std::int32_t>(1U << depth);
            const auto mask =
                depth == 0
                    ? static_cast<unsigned>(snapshot->occupied(minimum))
                    : snapshot->occupiedChildrenMask(
                          static_cast<LayerIndex>(depth - 1U),
                          spatialEncode({minimum.x / scale, minimum.y / scale, minimum.z / scale}));
            if (mask == 0) {
                if (!regions)
                    return true;
                const Int3 last{std::min(minimum.x + scale, dimensions.x) - 1,
                                std::min(minimum.y + scale, dimensions.y) - 1,
                                std::min(minimum.z + scale, dimensions.z) - 1};
                return writer.box(
                    InspectionLayer::regions,
                    {snapshot->voxelBounds(minimum).min, snapshot->voxelBounds(last).max},
                    reference,
                    ++region);
            }
            if (depth == 0)
                return !occupied
                       || writer.box(InspectionLayer::occupiedCells,
                                     snapshot->voxelBounds(minimum),
                                     reference);
            const auto half = scale / 2;
            for (unsigned child = 0; child < 8; ++child) {
                if (!regions && (mask & (1U << child)) == 0)
                    continue;
                if (!self(self,
                          {minimum.x + ((child & 1U) ? half : 0),
                           minimum.y + ((child & 2U) ? half : 0),
                           minimum.z + ((child & 4U) ? half : 0)},
                          depth - 1U,
                          reference * 8U + child))
                    return false;
            }
            return true;
        };
        if (!visit(visit, {}, level, 1))
            result.truncated |= settings.layers & result.available
                                & (inspectionLayer(InspectionLayer::regions)
                                   | inspectionLayer(InspectionLayer::occupiedCells));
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

std::uint64_t VolumeNavigationProvider::revision() const noexcept {
    return queryRevision().value_or(0);
}

std::optional<std::uint64_t> VolumeNavigationProvider::queryRevision() const noexcept {
    try {
        return volume_ ? std::optional{volume_->revision()} : std::nullopt;
    } catch (...) {
        // A deferred occupancy publication may fail. Never turn an unavailable generation
        // into a usable cache key or retained-route validity certificate.
        return std::nullopt;
    }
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
