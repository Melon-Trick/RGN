#pragma once

#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/world/occupancy/occlusion_voxel_set.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {

namespace engine_detail {
struct TemporaryObstaclePublication;
}

/// RAII owner for temporary occupied voxels applied to a mutable volume.
///
/// clear() retains ownership on failure so the caller can retry. If automatic cleanup fails,
/// destruction/move assignment transfer a preallocated removal record to the Volume. Its next
/// state access retries removal atomically and may propagate allocation failure; old snapshots
/// remain valid. Call clear() before releasing the owner when immediate confirmation is required.
class NavigationDynamicOcclusion final {
    static constexpr std::size_t defaultMaximumVoxelTests = 1'000'000;

public:
    /// Binds to @p volume; null creates an invalid object.
    explicit NavigationDynamicOcclusion(std::shared_ptr<Volume> volume);
    /// Admits the removal node/control block and voxel nodes/buckets before allocation. The
    /// ledger state follows deferred cleanup beyond this owner/Engine; null disables admission.
    /// Volume generation/publication scratch is separate. Refusal throws std::bad_alloc.
    NavigationDynamicOcclusion(std::shared_ptr<Volume> volume, const RetainedMemoryBudget* budget);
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
    /// Borrows current ownership. Invalid/moved-from owners return a shared empty set; its first
    /// initialization may allocate on some standard libraries, so this accessor is not noexcept.
    [[nodiscard]] const OcclusionVoxelSet& voxels() const;
    [[nodiscard]] bool update(const std::vector<Int3>& occupiedVoxels);
    [[nodiscard]] bool updateShape(NavigationShape shape,
                                   NavigationTransform transform = {},
                                   std::size_t maximumVoxelTests = defaultMaximumVoxelTests);
    [[nodiscard]] bool clear() noexcept;

private:
    friend struct engine_detail::TemporaryObstaclePublication;
    struct Replacement {
        explicit Replacement(NavigationDynamicOcclusion* value);
        Replacement(NavigationDynamicOcclusion* value, OcclusionVoxelSet replacement)
            : owner(value), voxels(std::move(replacement)) {}
        NavigationDynamicOcclusion* owner{};
        OcclusionVoxelSet voxels;
    };
    // Owners must be distinct and exclusively held by the caller. All affected volumes are
    // locked in address order; every generation is prepared before any state/owner is swapped.
    [[nodiscard]] static bool publish(std::span<Replacement> replacements);
    [[nodiscard]] std::optional<OcclusionVoxelSet> rasterize(NavigationShape shape,
                                                             NavigationTransform transform,
                                                             std::size_t maximumVoxelTests) const;
    void release() noexcept;
    std::shared_ptr<Volume> volume_;
    std::shared_ptr<detail::DeferredOcclusionRemoval> removal_;
};

} // namespace beyond_the_stars
