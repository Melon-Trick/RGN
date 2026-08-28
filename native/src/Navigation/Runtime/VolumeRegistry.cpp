#include <BeyondTheStars/Navigation/Runtime/VolumeRegistry.h>

#include <algorithm>
#include <mutex>

namespace beyond_the_stars {

bool VolumeRegistry::registerVolume(std::shared_ptr<Volume> volume) {
    if (!volume || !ids_.registerVolume(volume)) return false;
    const VolumeId id = volume->id();
    try {
        std::unique_lock lock(mutex_);
        if (std::any_of(volumes_.begin(), volumes_.end(), [&](const auto& current) {
                return current->id() == volume->id();
            })) return true;
        volumes_.push_back(std::move(volume));
        generation_.fetch_add(1);
        return true;
    } catch (...) {
        static_cast<void>(ids_.unregisterVolume(id));
        throw;
    }
}

bool VolumeRegistry::unregisterVolume(VolumeId id) {
    std::unique_lock lock(mutex_);
    const auto previous = volumes_.size();
    std::erase_if(volumes_, [&](const auto& current) { return current->id() == id; });
    if (volumes_.size() == previous) return false;
    static_cast<void>(ids_.unregisterVolume(id));
    generation_.fetch_add(1);
    return true;
}

void VolumeRegistry::clear() {
    std::unique_lock lock(mutex_);
    volumes_.clear();
    ids_.clear();
    generation_.fetch_add(1);
}

std::shared_ptr<Volume> VolumeRegistry::volume(VolumeId id) const {
    return ids_.findVolume(id);
}

std::shared_ptr<Volume> VolumeRegistry::volumeAt(Vec3 position) const {
    std::shared_lock lock(mutex_);
    std::shared_ptr<Volume> best;
    for (const auto& current : volumes_)
        if (current->contains(position) &&
            (!best || current->voxelSize() < best->voxelSize())) best = current;
    return best;
}

std::vector<VolumeId> VolumeRegistry::volumeIds() const {
    return ids_.loadedVolumeIds();
}

std::vector<std::shared_ptr<Volume>> VolumeRegistry::snapshot() const {
    std::shared_lock lock(mutex_);
    return volumes_;
}

std::shared_ptr<const NavigationSnapshot> VolumeRegistry::captureSnapshot() const {
    std::vector<std::shared_ptr<Volume>> sources;
    std::uint64_t capturedGeneration{};
    {
        std::shared_lock lock(mutex_);
        sources = volumes_;
        capturedGeneration = generation_.load();
    }
    std::vector<std::shared_ptr<Volume>> frozen;
    frozen.reserve(sources.size());
    for (const auto& source : sources) {
        const auto immutable = source->immutableSnapshot();
        frozen.push_back(std::const_pointer_cast<Volume>(immutable));
    }
    return std::shared_ptr<const NavigationSnapshot>(
        new NavigationSnapshot(capturedGeneration, std::move(frozen)));
}

PathResult VolumeRegistry::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options,
    float maximumInterVolumeGap) const {
    const auto volumes = snapshot();
    return NavigationPathCoordinator{}.find(
        volumes, start, goal, options, maximumInterVolumeGap);
}

MultiChunkRaycastHit VolumeRegistry::raycast(
    Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    const auto volumes = snapshot();
    return NavigationMultiChunkRaycaster::trace(
        volumes, start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
