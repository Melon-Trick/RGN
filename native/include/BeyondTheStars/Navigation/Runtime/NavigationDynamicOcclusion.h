#pragma once

#include <BeyondTheStars/Navigation/Volume/Volume.h>
#include <BeyondTheStars/Navigation/Foundation/NavigationShape.h>
#include <BeyondTheStars/Navigation/Foundation/NavigationTransform.h>

#include <memory>
#include <unordered_set>
#include <vector>

namespace beyond_the_stars {

class NavigationDynamicOcclusion final {
public:
    explicit NavigationDynamicOcclusion(std::shared_ptr<Volume> volume);
    ~NavigationDynamicOcclusion();
    NavigationDynamicOcclusion(const NavigationDynamicOcclusion&) = delete;
    NavigationDynamicOcclusion& operator=(const NavigationDynamicOcclusion&) = delete;
    NavigationDynamicOcclusion(NavigationDynamicOcclusion&& other) noexcept;
    NavigationDynamicOcclusion& operator=(NavigationDynamicOcclusion&& other) noexcept;

    [[nodiscard]] bool valid() const noexcept { return volume_ != nullptr; }
    [[nodiscard]] VolumeId volumeId() const noexcept { return volume_ ? volume_->id() : 0; }
    [[nodiscard]] const std::unordered_set<Int3, Int3Hash>& voxels() const noexcept {
        return voxels_;
    }
    [[nodiscard]] bool update(std::vector<Int3> occupiedVoxels);
    [[nodiscard]] bool updateShape(
        NavigationShape shape, NavigationTransform transform = {},
        std::size_t maximumVoxelTests = 1'000'000);
    [[nodiscard]] bool clear() noexcept;

private:
    std::shared_ptr<Volume> volume_;
    std::unordered_set<Int3, Int3Hash> voxels_;
};

} // namespace beyond_the_stars
