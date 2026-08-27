#include <BeyondTheStars/Nav3D/Nav3DDynamicOcclusion.h>

#include <mutex>
#include <utility>

namespace beyond_the_stars {

Nav3DDynamicOcclusion::Nav3DDynamicOcclusion(std::shared_ptr<Volume> volume)
    : volume_(std::move(volume)) {}

Nav3DDynamicOcclusion::~Nav3DDynamicOcclusion() {
    static_cast<void>(clear());
}

Nav3DDynamicOcclusion::Nav3DDynamicOcclusion(Nav3DDynamicOcclusion&& other) noexcept
    : volume_(std::move(other.volume_)), voxels_(std::move(other.voxels_)) {
    other.voxels_.clear();
}

Nav3DDynamicOcclusion& Nav3DDynamicOcclusion::operator=(
    Nav3DDynamicOcclusion&& other) noexcept {
    if (this == &other) return *this;
    static_cast<void>(clear());
    volume_ = std::move(other.volume_);
    voxels_ = std::move(other.voxels_);
    other.voxels_.clear();
    return *this;
}

bool Nav3DDynamicOcclusion::update(std::vector<Int3> occupiedVoxels) {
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

bool Nav3DDynamicOcclusion::clear() noexcept {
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
    auto updatedCounts = dynamicOcclusionCounts_;
    for (const Int3 coordinate : previous) {
        if (replacement.contains(coordinate)) continue;
        const auto found = updatedCounts.find(coordinate);
        if (found == updatedCounts.end() || found->second == 0) return false;
    }
    bool changed{};
    for (const Int3 coordinate : previous) {
        if (replacement.contains(coordinate)) continue;
        const auto found = updatedCounts.find(coordinate);
        if (found->second == 1) updatedCounts.erase(found);
        else --found->second;
        changed = true;
    }
    for (const Int3 coordinate : replacement) {
        if (previous.contains(coordinate)) continue;
        ++updatedCounts[coordinate];
        changed = true;
    }
    if (changed) {
        dynamicOcclusionCounts_.swap(updatedCounts);
        try {
            rebuildHierarchyLocked();
        } catch (...) {
            dynamicOcclusionCounts_.swap(updatedCounts);
            throw;
        }
        revision_.fetch_add(1);
    }
    return true;
}

} // namespace beyond_the_stars
