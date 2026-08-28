#include <BeyondTheStars/Navigation/Runtime/VolumeRegistry.h>

#include <BeyondTheStars/Navigation/Runtime/WorldManifest.h>

#include <atomic>
#include <mutex>

namespace beyond_the_stars {

struct VolumeRegistry::Impl {
    Impl()
        : current(std::make_shared<const detail::MutableWorldManifest>(
              1, std::vector<std::shared_ptr<Volume>>{})) {}

    std::mutex writerMutex;
    std::atomic<std::shared_ptr<const detail::MutableWorldManifest>> current;
};

VolumeRegistry::VolumeRegistry() : impl_(std::make_unique<Impl>()) {}
VolumeRegistry::~VolumeRegistry() = default;

bool VolumeRegistry::registerVolume(std::shared_ptr<Volume> volume) {
    if (!volume || volume->id() == 0) return false;
    std::lock_guard lock(impl_->writerMutex);
    const auto current = impl_->current.load(std::memory_order_acquire);
    if (const auto existing = current->volume(volume->id()))
        return existing.get() == volume.get();

    auto volumes = current->volumes();
    volumes.push_back(std::move(volume));
    auto replacement = std::make_shared<const detail::MutableWorldManifest>(
        current->generation() + 1, std::move(volumes));
    impl_->current.store(std::move(replacement), std::memory_order_release);
    return true;
}

bool VolumeRegistry::unregisterVolume(VolumeId id) {
    std::lock_guard lock(impl_->writerMutex);
    const auto current = impl_->current.load(std::memory_order_acquire);
    if (!current->volume(id)) return false;

    std::vector<std::shared_ptr<Volume>> volumes;
    volumes.reserve(current->volumes().size() - 1);
    for (const auto& volume : current->volumes())
        if (volume->id() != id) volumes.push_back(volume);
    auto replacement = std::make_shared<const detail::MutableWorldManifest>(
        current->generation() + 1, std::move(volumes));
    impl_->current.store(std::move(replacement), std::memory_order_release);
    return true;
}

void VolumeRegistry::clear() {
    std::lock_guard lock(impl_->writerMutex);
    const auto current = impl_->current.load(std::memory_order_acquire);
    auto replacement = std::make_shared<const detail::MutableWorldManifest>(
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

std::vector<std::shared_ptr<Volume>> VolumeRegistry::snapshot() const {
    return impl_->current.load(std::memory_order_acquire)->volumes();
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
    return std::shared_ptr<const NavigationSnapshot>(
        new NavigationSnapshot(source->generation(), std::move(frozen)));
}

PathResult VolumeRegistry::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options,
    float maximumInterVolumeGap) const {
    const auto world = impl_->current.load(std::memory_order_acquire);
    std::vector<VolumeId> route;
    if (maximumInterVolumeGap == 0.0F) {
        const NavigationChunkRoute cached = world->route(start, goal);
        route.assign(cached.chunks.begin(), cached.chunks.end());
    }
    return NavigationPathCoordinator{}.find(
        world->volumes(), start, goal, options, maximumInterVolumeGap, route);
}

MultiChunkRaycastHit VolumeRegistry::raycast(
    Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    const auto world = impl_->current.load(std::memory_order_acquire);
    return NavigationMultiChunkRaycaster::trace(
        world->volumes(), start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
