#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>
#include <beyond_the_stars/navigation/runtime/navigation_snapshot.h>
#include <beyond_the_stars/navigation/runtime/world_state.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct NavigationSnapshot::Impl {
    Impl(std::uint64_t generation, std::vector<std::shared_ptr<const Volume>> volumes)
        : world(generation, std::move(volumes)) {}
    Impl(std::uint64_t generation,
         std::vector<std::shared_ptr<const Volume>> volumes,
         std::vector<NavigationPortal> portals)
        : world(generation, std::move(volumes), std::move(portals)) {}

    detail::ImmutableWorldState world;
};

NavigationSnapshot::NavigationSnapshot(std::uint64_t generation,
                                       std::vector<std::shared_ptr<const Volume>> volumes)
    : impl_(std::make_unique<const Impl>(generation, std::move(volumes))) {}

NavigationSnapshot::NavigationSnapshot(std::uint64_t generation,
                                       std::vector<std::shared_ptr<const Volume>> volumes,
                                       std::vector<NavigationPortal> portals)
    : impl_(std::make_unique<const Impl>(generation, std::move(volumes), std::move(portals))) {}

NavigationSnapshot::~NavigationSnapshot() = default;

std::uint64_t NavigationSnapshot::generation() const noexcept {
    return impl_->world.generation();
}

const std::vector<NavigationSnapshotVolume>& NavigationSnapshot::manifest() const noexcept {
    return impl_->world.metadata();
}

std::size_t NavigationSnapshot::volumeCount() const noexcept {
    return impl_->world.volumes().size();
}

std::optional<NavigationSnapshotVolume> NavigationSnapshot::volume(VolumeId id) const {
    const auto* metadata = impl_->world.metadata(id);
    return metadata ? std::optional<NavigationSnapshotVolume>(*metadata) : std::nullopt;
}

std::optional<VolumeId> NavigationSnapshot::volumeAt(Vec3 position) const {
    const auto found = impl_->world.volumeAt(position);
    return found ? std::optional<VolumeId>(found->id()) : std::nullopt;
}

PathResult NavigationSnapshot::findPath(Vec3 start,
                                        Vec3 goal,
                                        const QueryOptions& options,
                                        float maximumInterVolumeGap) const {
    if (maximumInterVolumeGap == 0.0F) {
        const NavigationRoute route = impl_->world.route(start, goal);
        if (route)
            return NavigationPlanner::findPathAlongRoute(
                impl_->world.volumes(), start, goal, route, options);
        if (!impl_->world.volumeAt(start) || !impl_->world.volumeAt(goal))
            return {
                PathStatus::invalidRequest, {}, "start and goal must be inside registered volumes"};
        return {PathStatus::noPath, {}, "no connected volume route"};
    }
    return NavigationPlanner::findPath(
        impl_->world.volumes(), start, goal, options, maximumInterVolumeGap);
}

MultiChunkRaycastHit
NavigationSnapshot::raycast(Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    return NavigationMultiChunkRaycaster::trace(
        impl_->world.volumes(), start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
