#include <BeyondTheStars/Navigation/NavigationWorldSubsystem.h>

#include <algorithm>
#include <mutex>

namespace beyond_the_stars {

bool NavigationWorldSubsystem::registerVolume(std::shared_ptr<Volume> volume) {
    if (!volume || !ids_.registerVolume(volume)) return false;
    const VolumeId id = volume->id();
    try {
        std::unique_lock lock(mutex_);
        if (std::any_of(volumes_.begin(), volumes_.end(), [&](const auto& current) {
                return current->id() == volume->id();
            })) return true;
        volumes_.push_back(std::move(volume));
        return true;
    } catch (...) {
        static_cast<void>(ids_.unregisterVolume(id));
        throw;
    }
}

bool NavigationWorldSubsystem::unregisterVolume(VolumeId id) {
    std::unique_lock lock(mutex_);
    const auto previous = volumes_.size();
    std::erase_if(volumes_, [&](const auto& current) { return current->id() == id; });
    if (volumes_.size() == previous) return false;
    static_cast<void>(ids_.unregisterVolume(id));
    return true;
}

void NavigationWorldSubsystem::clear() {
    std::unique_lock lock(mutex_);
    volumes_.clear();
    ids_.clear();
}

std::shared_ptr<Volume> NavigationWorldSubsystem::volume(VolumeId id) const {
    return ids_.findVolume(id);
}

std::shared_ptr<Volume> NavigationWorldSubsystem::volumeAt(Vec3 position) const {
    std::shared_lock lock(mutex_);
    std::shared_ptr<Volume> best;
    for (const auto& current : volumes_)
        if (current->contains(position) &&
            (!best || current->voxelSize() < best->voxelSize())) best = current;
    return best;
}

std::vector<VolumeId> NavigationWorldSubsystem::volumeIds() const {
    return ids_.loadedVolumeIds();
}

std::vector<std::shared_ptr<Volume>> NavigationWorldSubsystem::snapshot() const {
    std::shared_lock lock(mutex_);
    return volumes_;
}

PathResult NavigationWorldSubsystem::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options,
    float maximumInterVolumeGap) const {
    const auto volumes = snapshot();
    return NavigationPathCoordinator{}.find(
        volumes, start, goal, options, maximumInterVolumeGap);
}

MultiChunkRaycastHit NavigationWorldSubsystem::raycast(
    Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    const auto volumes = snapshot();
    return NavigationMultiChunkRaycaster::trace(
        volumes, start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
