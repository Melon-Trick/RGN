#pragma once

#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>

#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars {

/// Traversed voxel qualified by its owning volume.
struct MultiChunkTraversalVoxel {
    VolumeId volume{};
    Int3 voxel{};
};

/// Raycast result extended with hit volume and cross-volume traversal.
struct MultiChunkRaycastHit : RaycastHit {
    VolumeId volume{};
    std::vector<MultiChunkTraversalVoxel> multiChunkTraversal;
};

/// Segment traversal across volumes in a shared frame. Each volume clips the segment;
/// gaps outside the supplied volumes are not treated as occupied or certified for navigation.
class NavigationMultiChunkRaycaster final {
public:
    [[nodiscard]] static MultiChunkRaycastHit
    trace(std::span<const std::shared_ptr<Volume>> volumes, const RaycastQuery& query) {
        return trace(volumes, query.start, query.end, query.radius, query.collectTraversal);
    }
    [[nodiscard]] static MultiChunkRaycastHit
    trace(std::span<const std::shared_ptr<const Volume>> volumes, const RaycastQuery& query) {
        return trace(volumes, query.start, query.end, query.radius, query.collectTraversal);
    }
    /// Traces through mutable volume owners without mutating them.
    [[nodiscard]] static MultiChunkRaycastHit
    trace(std::span<const std::shared_ptr<Volume>> volumes,
          Vec3 start,
          Vec3 end,
          float radius = 0.0F,
          bool collectTraversal = false);
    [[nodiscard]] static MultiChunkRaycastHit
    trace(std::span<const std::shared_ptr<const Volume>> volumes,
          Vec3 start,
          Vec3 end,
          float radius = 0.0F,
          bool collectTraversal = false);
    [[nodiscard]] static bool lineOfSight(const std::span<const std::shared_ptr<Volume>> volumes,
                                          const Vec3 start,
                                          const Vec3 end,
                                          const float radius = 0.0F) {
        return !trace(volumes, start, end, radius, false).blocked;
    }
    [[nodiscard]] static bool lineOfSight(std::span<const std::shared_ptr<const Volume>> volumes,
                                          const Vec3 start,
                                          const Vec3 end,
                                          const float radius = 0.0F) {
        return !trace(volumes, start, end, radius, false).blocked;
    }
};

} // namespace beyond_the_stars
