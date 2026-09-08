#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <memory>
#include <optional>
#include <span>
#include <unordered_set>
#include <vector>

namespace beyond_the_stars {

namespace engine_detail {
struct TemporaryObstaclePublication;
}

/// RAII owner for temporary occupied voxels applied to a mutable volume.
///
/// clear() retains ownership on failure so the caller can retry. Destruction attempts clear()
/// but cannot report a failure; callers requiring confirmed removal must clear before releasing
/// the owner. Move assignment also attempts to clear the previous ownership before replacing it.
class NavigationDynamicOcclusion final {
    static constexpr std::size_t defaultMaximumVoxelTests = 1'000'000;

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
                                   std::size_t maximumVoxelTests = defaultMaximumVoxelTests);
    [[nodiscard]] bool clear() noexcept;

private:
    friend struct engine_detail::TemporaryObstaclePublication;
    struct Replacement {
        NavigationDynamicOcclusion* owner{};
        std::unordered_set<Int3, Int3Hash> voxels;
    };
    // Owners must be distinct and exclusively held by the caller. All affected volumes are
    // locked in address order; every generation is prepared before any state/owner is swapped.
    [[nodiscard]] static bool publish(std::span<Replacement> replacements);
    [[nodiscard]] std::optional<std::unordered_set<Int3, Int3Hash>> rasterize(
        NavigationShape shape, NavigationTransform transform, std::size_t maximumVoxelTests) const;
    std::shared_ptr<Volume> volume_;
    std::unordered_set<Int3, Int3Hash> voxels_;
};

} // namespace beyond_the_stars
