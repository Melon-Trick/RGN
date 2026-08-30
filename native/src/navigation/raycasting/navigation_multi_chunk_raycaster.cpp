#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>
#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <span>
#include <utility>

namespace beyond_the_stars {
namespace {

template <typename VolumePointer>
MultiChunkRaycastHit traceVolumes(std::span<const VolumePointer> volumes,
                                  Vec3 start,
                                  Vec3 end,
                                  float radius,
                                  bool collectTraversal) {
    MultiChunkRaycastHit result;
    if (!start.finite() || !end.finite() || !std::isfinite(radius) || radius < 0.0F) {
        result.blocked = true;
        result.fraction = 0.0F;
        result.position = start;
        return result;
    }
    result.position = end;
    std::size_t visited{};
    for (const auto& volume : volumes) {
        if (!volume) {
            result.blocked = true;
            result.fraction = 0.0F;
            result.position = start;
            return result;
        }
        RaycastHit local =
            NavigationRaycaster::trace(*volume, start, end, radius, collectTraversal);
        visited += local.visitedVoxelCount;
        if (collectTraversal)
            for (const Int3 coordinate : local.traversal)
                result.multiChunkTraversal.push_back({volume->id(), coordinate});
        if (local.blocked && (!result.blocked || local.fraction < result.fraction)) {
            static_cast<RaycastHit&>(result) = std::move(local);
            result.volume = volume->id();
        }
    }
    result.visitedVoxelCount = visited;
    return result;
}

} // namespace

MultiChunkRaycastHit
NavigationMultiChunkRaycaster::trace(std::span<const std::shared_ptr<Volume>> volumes,
                                     Vec3 start,
                                     Vec3 end,
                                     float radius,
                                     bool collectTraversal) {
    return traceVolumes(volumes, start, end, radius, collectTraversal);
}

MultiChunkRaycastHit
NavigationMultiChunkRaycaster::trace(std::span<const std::shared_ptr<const Volume>> volumes,
                                     Vec3 start,
                                     Vec3 end,
                                     float radius,
                                     bool collectTraversal) {
    return traceVolumes(volumes, start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
