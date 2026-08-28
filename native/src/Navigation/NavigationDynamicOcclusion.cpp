#include <BeyondTheStars/Navigation/NavigationDynamicOcclusion.h>
#include <BeyondTheStars/Navigation/VolumeStorage.h>

#include <algorithm>
#include <mutex>
#include <optional>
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
    bool changed{};
    std::optional<Int3> removedMinimum;
    std::optional<Int3> removedMaximum;
    std::optional<Int3> addedMinimum;
    std::optional<Int3> addedMaximum;
    const auto recordChange = [](Int3 coordinate, std::optional<Int3>& minimum,
                                 std::optional<Int3>& maximum) {
        if (!minimum) {
            minimum = coordinate;
            maximum = coordinate;
            return;
        }
        minimum->x = std::min(minimum->x, coordinate.x);
        minimum->y = std::min(minimum->y, coordinate.y);
        minimum->z = std::min(minimum->z, coordinate.z);
        maximum->x = std::max(maximum->x, coordinate.x);
        maximum->y = std::max(maximum->y, coordinate.y);
        maximum->z = std::max(maximum->z, coordinate.z);
    };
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
        std::vector<std::pair<Int3, bool>> clearanceChanges;
        const auto recordEffectiveChange = [&](Int3 coordinate) {
            const bool wasOccupied = storage_->occupied.contains(coordinate) ||
                                     storage_->dynamicOcclusionCounts.contains(coordinate);
            const bool isOccupied = storage_->occupied.contains(coordinate) ||
                                    updatedCounts.contains(coordinate);
            if (wasOccupied == isOccupied) return;
            clearanceChanges.emplace_back(coordinate, isOccupied);
            if (isOccupied)
                recordChange(coordinate, addedMinimum, addedMaximum);
            else
                recordChange(coordinate, removedMinimum, removedMaximum);
        };
        for (const Int3 coordinate : previous)
            if (!replacement.contains(coordinate))
                recordEffectiveChange(coordinate);
        for (const Int3 coordinate : replacement)
            if (!previous.contains(coordinate))
                recordEffectiveChange(coordinate);

        detachForWriteLocked();
        storage_->dynamicOcclusionCounts.swap(updatedCounts);
        if (removedMinimum)
            invalidateClearanceFieldLocked(*removedMinimum, *removedMaximum);
        if (addedMinimum)
            invalidateClearanceFieldLocked(*addedMinimum, *addedMaximum);
        updateClearanceFieldLocked(clearanceChanges);
        std::vector<Int3> hierarchyChanges;
        hierarchyChanges.reserve(clearanceChanges.size());
        for (const auto& [coordinate, occupied] : clearanceChanges) {
            static_cast<void>(occupied);
            hierarchyChanges.push_back(coordinate);
        }
        updateHierarchyLocked(hierarchyChanges);
        revision_.fetch_add(1);
    }
    return true;
}

} // namespace beyond_the_stars
