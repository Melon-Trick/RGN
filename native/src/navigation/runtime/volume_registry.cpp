#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>
#include <beyond_the_stars/navigation/runtime/navigation_snapshot.h>
#include <beyond_the_stars/navigation/runtime/volume_registry.h>
#include <beyond_the_stars/navigation/runtime/world_state.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct VolumeRegistry::Impl {
    Impl()
        : current(std::make_shared<const detail::MutableWorldState>(
              1, std::vector<std::shared_ptr<Volume>>{})) {}

    std::mutex writerMutex;
    std::atomic<std::shared_ptr<const detail::MutableWorldState>> current;
};

VolumeRegistry::VolumeRegistry() : impl_(std::make_unique<Impl>()) {}
VolumeRegistry::~VolumeRegistry() = default;

bool VolumeRegistry::registerVolume(std::shared_ptr<Volume> volume) {
    const std::shared_ptr<Volume> candidate = std::move(volume);
    return registerVolumes(std::span{&candidate, 1});
}

bool VolumeRegistry::registerVolumes(std::span<const std::shared_ptr<Volume>> volumes) {
    if (volumes.empty())
        return false;
    std::lock_guard lock(impl_->writerMutex);
    const auto current = impl_->current.load(std::memory_order_acquire);
    std::unordered_map<VolumeId, const Volume*> identities;
    identities.reserve(current->volumes().size() + volumes.size());
    for (const auto& existing : current->volumes())
        identities.emplace(existing->id(), existing.get());

    std::vector<std::shared_ptr<Volume>> additions;
    additions.reserve(volumes.size());
    for (const auto& volume : volumes) {
        if (!volume || volume->id() == 0)
            return false;
        const auto [found, inserted] = identities.emplace(volume->id(), volume.get());
        if (!inserted) {
            if (found->second != volume.get())
                return false;
            continue;
        }
        additions.push_back(volume);
    }
    if (additions.empty())
        return true;

    auto replacementVolumes = current->volumes();
    replacementVolumes.insert(replacementVolumes.end(), additions.begin(), additions.end());
    std::shared_ptr<const detail::MutableWorldState> replacement;
    if (current->explicitTopology())
        replacement = std::make_shared<const detail::MutableWorldState>(
            current->generation() + 1, std::move(replacementVolumes), current->portals());
    else
        replacement = std::make_shared<const detail::MutableWorldState>(
            current->generation() + 1, std::move(replacementVolumes));
    if (!replacement->valid())
        return false;
    impl_->current.store(std::move(replacement), std::memory_order_release);
    return true;
}

bool VolumeRegistry::publishWorld(std::span<const std::shared_ptr<Volume>> volumes,
                                  std::span<const NavigationPortal> portals) {
    std::lock_guard lock(impl_->writerMutex);
    std::unordered_set<VolumeId> ids;
    ids.reserve(volumes.size());
    std::vector<std::shared_ptr<Volume>> published;
    published.reserve(volumes.size());
    for (const auto& volume : volumes) {
        if (!volume || volume->id() == 0 || !ids.insert(volume->id()).second)
            return false;
        published.push_back(volume);
    }
    const auto current = impl_->current.load(std::memory_order_acquire);
    auto replacement = std::make_shared<const detail::MutableWorldState>(
        current->generation() + 1,
        std::move(published),
        std::vector<NavigationPortal>(portals.begin(), portals.end()));
    if (!replacement->valid())
        return false;
    impl_->current.store(std::move(replacement), std::memory_order_release);
    return true;
}

bool VolumeRegistry::unregisterVolume(VolumeId id) {
    return unregisterVolumes(std::span{&id, 1});
}

bool VolumeRegistry::unregisterVolumes(std::span<const VolumeId> ids) {
    if (ids.empty())
        return false;
    std::lock_guard lock(impl_->writerMutex);
    const auto current = impl_->current.load(std::memory_order_acquire);
    std::unordered_set<VolumeId> removals;
    removals.reserve(ids.size());
    for (const VolumeId id : ids)
        if (id == 0 || !removals.insert(id).second || !current->volume(id))
            return false;

    std::vector<std::shared_ptr<Volume>> volumes;
    volumes.reserve(current->volumes().size() - removals.size());
    for (const auto& volume : current->volumes())
        if (!removals.contains(volume->id()))
            volumes.push_back(volume);
    std::shared_ptr<const detail::MutableWorldState> replacement;
    if (current->explicitTopology()) {
        std::vector<NavigationPortal> portals;
        for (const NavigationPortal& portal : current->portals())
            if (!removals.contains(portal.from) && !removals.contains(portal.to))
                portals.push_back(portal);
        replacement = std::make_shared<const detail::MutableWorldState>(
            current->generation() + 1, std::move(volumes), std::move(portals));
    } else
        replacement = std::make_shared<const detail::MutableWorldState>(current->generation() + 1,
                                                                        std::move(volumes));
    if (!replacement->valid())
        return false;
    impl_->current.store(std::move(replacement), std::memory_order_release);
    return true;
}

void VolumeRegistry::clear() {
    std::lock_guard lock(impl_->writerMutex);
    const auto current = impl_->current.load(std::memory_order_acquire);
    std::shared_ptr<const detail::MutableWorldState> replacement;
    if (current->explicitTopology())
        replacement = std::make_shared<const detail::MutableWorldState>(
            current->generation() + 1,
            std::vector<std::shared_ptr<Volume>>{},
            std::vector<NavigationPortal>{});
    else
        replacement = std::make_shared<const detail::MutableWorldState>(
            current->generation() + 1, std::vector<std::shared_ptr<Volume>>{});
    impl_->current.store(std::move(replacement), std::memory_order_release);
}

std::shared_ptr<Volume> VolumeRegistry::volume(VolumeId id) const {
    return impl_->current.load(std::memory_order_acquire)->volume(id);
}

std::shared_ptr<Volume> VolumeRegistry::volumeAt(Vec3 position) const {
    return impl_->current.load(std::memory_order_acquire)->volumeAt(position);
}

std::vector<VolumeId> VolumeRegistry::volumeIds() const {
    return impl_->current.load(std::memory_order_acquire)->volumeIds();
}

std::uint64_t VolumeRegistry::generation() const noexcept {
    return impl_->current.load(std::memory_order_acquire)->generation();
}

std::shared_ptr<const NavigationSnapshot> VolumeRegistry::captureSnapshot() const {
    const auto source = impl_->current.load(std::memory_order_acquire);
    std::vector<std::shared_ptr<const Volume>> frozen;
    frozen.reserve(source->volumes().size());
    for (const auto& volume : source->volumes())
        frozen.push_back(volume->immutableSnapshot());
    if (source->explicitTopology())
        return std::shared_ptr<const NavigationSnapshot>(
            new NavigationSnapshot(source->generation(), std::move(frozen), source->portals()));
    return std::shared_ptr<const NavigationSnapshot>(
        new NavigationSnapshot(source->generation(), std::move(frozen)));
}

PathResult VolumeRegistry::findPath(Vec3 start,
                                    Vec3 goal,
                                    const QueryOptions& options,
                                    float maximumInterVolumeGap) const {
    const auto world = impl_->current.load(std::memory_order_acquire);
    if (maximumInterVolumeGap == 0.0F) {
        const NavigationRoute route = world->route(start, goal);
        if (route)
            return NavigationPlanner::findPathAlongRoute(
                world->volumes(), start, goal, route, options);
        if (!world->volumeAt(start) || !world->volumeAt(goal))
            return {
                PathStatus::invalidRequest, {}, "start and goal must be inside registered volumes"};
        return {PathStatus::noPath, {}, "no connected volume route"};
    }
    return NavigationPlanner::findPath(
        world->volumes(), start, goal, options, maximumInterVolumeGap);
}

MultiChunkRaycastHit
VolumeRegistry::raycast(Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    const auto world = impl_->current.load(std::memory_order_acquire);
    return NavigationMultiChunkRaycaster::trace(
        world->volumes(), start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
