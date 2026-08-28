#include <beyond_the_stars/navigation.hpp>

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathCoordinator.h>

#include <algorithm>
#include <mutex>

namespace beyond_the_stars {

bool NavigationSystem::addVolume(std::shared_ptr<Volume> value) {
    if (!value) return false;
    std::unique_lock lock(mutex_);
    if (std::any_of(volumes_.begin(), volumes_.end(), [&](const auto& entry) {
            return entry->id() == value->id();
        })) return false;
    volumes_.push_back(std::move(value));
    return true;
}

bool NavigationSystem::removeVolume(VolumeId id) {
    std::unique_lock lock(mutex_);
    const auto oldSize = volumes_.size();
    std::erase_if(volumes_, [&](const auto& entry) { return entry->id() == id; });
    return volumes_.size() != oldSize;
}

void NavigationSystem::clear() {
    std::unique_lock lock(mutex_);
    volumes_.clear();
}

std::shared_ptr<Volume> NavigationSystem::volume(VolumeId id) const {
    std::shared_lock lock(mutex_);
    const auto found = std::find_if(volumes_.begin(), volumes_.end(),
                                    [&](const auto& entry) { return entry->id() == id; });
    return found == volumes_.end() ? nullptr : *found;
}

std::shared_ptr<Volume> NavigationSystem::volumeAt(Vec3 position) const {
    std::shared_lock lock(mutex_);
    std::shared_ptr<Volume> best;
    for (const auto& entry : volumes_)
        if (entry->contains(position) &&
            (!best || entry->voxelSize() < best->voxelSize())) best = entry;
    return best;
}

std::vector<VolumeId> NavigationSystem::volumeIds() const {
    std::shared_lock lock(mutex_);
    std::vector<VolumeId> result;
    result.reserve(volumes_.size());
    for (const auto& entry : volumes_) result.push_back(entry->id());
    return result;
}

PathResult NavigationSystem::findPath(const NavigationQuery& query) const {
    std::vector<std::shared_ptr<Volume>> snapshot;
    {
        std::shared_lock lock(mutex_);
        snapshot = volumes_;
    }
    return NavigationPathCoordinator{}.find(
        snapshot, query.start, query.goal, query.pathfinding,
        query.maximumInterVolumeGap);
}

} // namespace beyond_the_stars
