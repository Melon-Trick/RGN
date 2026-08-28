#include <BeyondTheStars/Navigation/NavigationVolumeIDSystem.h>

#include <algorithm>
#include <mutex>
#include <unordered_set>

namespace beyond_the_stars {

bool NavigationVolumeIDSystem::registerVolume(const std::shared_ptr<Volume>& volume) {
    if (!volume || volume->id() == 0) return false;
    std::unique_lock lock(mutex_);
    const auto found = volumes_.find(volume->id());
    if (found != volumes_.end()) {
        const auto existing = found->second.lock();
        if (existing) return existing.get() == volume.get();
        found->second = volume;
        return true;
    }
    return volumes_.emplace(volume->id(), volume).second;
}

bool NavigationVolumeIDSystem::unregisterVolume(VolumeId id) noexcept {
    std::unique_lock lock(mutex_);
    return volumes_.erase(id) != 0;
}

void NavigationVolumeIDSystem::clear() noexcept {
    std::unique_lock lock(mutex_);
    volumes_.clear();
}

std::shared_ptr<Volume> NavigationVolumeIDSystem::findVolume(VolumeId id) const {
    std::shared_lock lock(mutex_);
    const auto found = volumes_.find(id);
    return found == volumes_.end() ? nullptr : found->second.lock();
}

std::vector<VolumeId> NavigationVolumeIDSystem::loadedVolumeIds() const {
    std::shared_lock lock(mutex_);
    std::vector<VolumeId> result;
    result.reserve(volumes_.size());
    for (const auto& [id, volume] : volumes_)
        if (!volume.expired()) result.push_back(id);
    std::sort(result.begin(), result.end());
    return result;
}

bool NavigationVolumeIDSystem::validateNoCollisions() const {
    std::shared_lock lock(mutex_);
    for (const auto& [id, volume] : volumes_)
        if (id == 0 || volume.expired()) return false;
    return true;
}

bool NavigationVolumeIDSystem::validateNoCollisions(
    std::span<const std::shared_ptr<Volume>> volumes) {
    std::unordered_set<VolumeId> ids;
    ids.reserve(volumes.size());
    for (const auto& volume : volumes)
        if (!volume || volume->id() == 0 || !ids.insert(volume->id()).second) return false;
    return true;
}

} // namespace beyond_the_stars
