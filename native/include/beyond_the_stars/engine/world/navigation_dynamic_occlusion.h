#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <memory>
#include <unordered_set>
#include <vector>

namespace beyond_the_stars {

/// RAII owner for temporary occupied voxels applied to a mutable volume.
///
/// Moving or destroying the object clears its owned occlusion, preventing stale dynamic obstacles.
class NavigationDynamicOcclusion final {
public:
    /// Binds to @p volume; null creates an invalid object.
    explicit NavigationDynamicOcclusion(std::shared_ptr<Volume> volume);
    ~NavigationDynamicOcclusion();
    NavigationDynamicOcclusion(const NavigationDynamicOcclusion&) = delete;
    NavigationDynamicOcclusion& operator=(const NavigationDynamicOcclusion&) = delete;
    NavigationDynamicOcclusion(NavigationDynamicOcclusion&& other) noexcept;
    NavigationDynamicOcclusion& operator=(NavigationDynamicOcclusion&& other) noexcept;

    [[nodiscard]] bool valid() const noexcept {
        return volume_ != nullptr;
    }
    [[nodiscard]] VolumeId volumeId() const noexcept {
        return volume_ ? volume_->id() : 0;
    }
    [[nodiscard]] const std::unordered_set<Int3, Int3Hash>& voxels() const noexcept {
        return voxels_;
    }
    [[nodiscard]] bool update(const std::vector<Int3>& occupiedVoxels);
    [[nodiscard]] bool updateShape(NavigationShape shape,
                                   NavigationTransform transform = {},
                                   std::size_t maximumVoxelTests = 1'000'000);
    [[nodiscard]] bool clear() noexcept;

private:
    std::shared_ptr<Volume> volume_;
    std::unordered_set<Int3, Int3Hash> voxels_;
};

} // namespace beyond_the_stars
