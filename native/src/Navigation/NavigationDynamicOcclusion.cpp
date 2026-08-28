#include <BeyondTheStars/Navigation/NavigationDynamicOcclusion.h>
#include <BeyondTheStars/Navigation/VolumeStorage.h>

#include <mutex>
#include <utility>

namespace beyond_the_stars {

NavigationDynamicOcclusion::NavigationDynamicOcclusion(std::shared_ptr<Volume> volume)
    : volume_(std::move(volume)) {}

NavigationDynamicOcclusion::~NavigationDynamicOcclusion() {
    static_cast<void>(clear());
}

NavigationDynamicOcclusion::NavigationDynamicOcclusion(NavigationDynamicOcclusion&& other) noexcept
    : volume_(std::move(other.volume_)), voxels_(std::move(other.voxels_)) {
    other.voxels_.clear();
}

NavigationDynamicOcclusion& NavigationDynamicOcclusion::operator=(
    NavigationDynamicOcclusion&& other) noexcept {
    if (this == &other) return *this;
    static_cast<void>(clear());
    volume_ = std::move(other.volume_);
    voxels_ = std::move(other.voxels_);
    other.voxels_.clear();
    return *this;
}

bool NavigationDynamicOcclusion::update(std::vector<Int3> occupiedVoxels) {
    if (!volume_) return false;
    std::unordered_set<Int3, Int3Hash> replacement;
    replacement.reserve(occupiedVoxels.size());
    for (const Int3 coordinate : occupiedVoxels) {
        if (!volume_->contains(coordinate)) return false;
        replacement.insert(coordinate);
    }
    if (!volume_->replaceDynamicOcclusion(voxels_, replacement)) return false;
    voxels_ = std::move(replacement);
    return true;
}

bool NavigationDynamicOcclusion::clear() noexcept {
    if (!volume_ || voxels_.empty()) return true;
    try {
        const std::unordered_set<Int3, Int3Hash> empty;
        if (!volume_->replaceDynamicOcclusion(voxels_, empty)) return false;
        voxels_.clear();
        return true;
    } catch (...) {
        return false;
    }
}

bool Volume::replaceDynamicOcclusion(
    const std::unordered_set<Int3, Int3Hash>& previous,
    const std::unordered_set<Int3, Int3Hash>& replacement) {
    for (const Int3 coordinate : replacement)
        if (!contains(coordinate)) return false;

    std::unique_lock lock(mutex_);
    auto updatedCounts = storage_->dynamicOcclusionCounts;
    for (const Int3 coordinate : previous) {
        if (replacement.contains(coordinate)) continue;
        const auto found = updatedCounts.find(coordinate);
        if (found == updatedCounts.end() || found->second == 0) return false;
    }
    OccupancyDelta delta;
    for (const Int3 coordinate : previous) {
        if (replacement.contains(coordinate)) continue;
        const auto found = updatedCounts.find(coordinate);
        if (found->second == 1) updatedCounts.erase(found);
        else --found->second;
        delta.dynamicTouched.push_back(coordinate);
    }
    for (const Int3 coordinate : replacement) {
        if (previous.contains(coordinate)) continue;
        ++updatedCounts[coordinate];
        delta.dynamicTouched.push_back(coordinate);
    }
    if (delta.dynamicTouched.empty()) return true;
    delta.dynamicCounts = std::move(updatedCounts);
    delta.reportedChangeCount = delta.dynamicTouched.size();
    static_cast<void>(applyOccupancyDeltaLocked(std::move(delta)));
    return true;
}

} // namespace beyond_the_stars
