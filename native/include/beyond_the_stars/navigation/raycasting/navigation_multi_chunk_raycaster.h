#pragma once

#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>

#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars {

struct MultiChunkTraversalVoxel {
    VolumeId volume{};
    Int3 voxel{};
};

struct MultiChunkRaycastHit : RaycastHit {
    VolumeId volume{};
    std::vector<MultiChunkTraversalVoxel> multiChunkTraversal;
};

class NavigationMultiChunkRaycaster final {
public:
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
    [[nodiscard]] static bool lineOfSight(std::span<const std::shared_ptr<Volume>> volumes,
                                          Vec3 start,
                                          Vec3 end,
                                          float radius = 0.0F) {
        return !trace(volumes, start, end, radius, false).blocked;
    }
    [[nodiscard]] static bool lineOfSight(std::span<const std::shared_ptr<const Volume>> volumes,
                                          Vec3 start,
                                          Vec3 end,
                                          float radius = 0.0F) {
        return !trace(volumes, start, end, radius, false).blocked;
    }
};

} // namespace beyond_the_stars
