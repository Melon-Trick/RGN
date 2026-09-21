#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <span>

namespace beyond_the_stars {

ConeCastResult castCone(const Volume& volume, const Cone& cone, std::size_t maximumResults) {
    ConeCastResult result;
    if (!cone.origin.finite() || !cone.direction.finite() || !std::isfinite(cone.length)
        || !std::isfinite(cone.halfAngleRadians) || cone.length <= 0.0F
        || cone.direction.lengthSquared() <= 1.0e-12F || cone.halfAngleRadians <= 0.0F
        || cone.halfAngleRadians >= math::halfPi)
        return result;
    const Vec3 direction = cone.direction.normalized();
    const float cosine = std::cos(cone.halfAngleRadians);
    for (const Int3 coordinate : volume.occupiedVoxels()) {
        ++result.testedVoxelCount;
        const Vec3 offset = volume.voxelCenter(coordinate) - cone.origin;
        const float range = offset.length();
        if (range > cone.length + volume.voxelSize() * 0.8660254F || range <= 1.0e-6F)
            continue;
        if (dot(offset / range, direction) < cosine)
            continue;
        if (result.occupiedVoxels.size() == maximumResults) {
            result.truncated = true;
            break;
        }
        result.occupiedVoxels.push_back(coordinate);
    }
    return result;
}

namespace {
template <typename VolumePointer>
MultiChunkConeCastResult
castVolumes(std::span<const VolumePointer> volumes, const Cone& cone, std::size_t maximumResults) {
    MultiChunkConeCastResult result;
    for (const auto& volume : volumes) {
        if (!volume) {
            result.truncated = true;
            return result;
        }
        const std::size_t remaining = maximumResults > result.occupiedVoxels.size()
                                          ? maximumResults - result.occupiedVoxels.size()
                                          : 0;
        ConeCastResult local = castCone(*volume, cone, remaining);
        result.testedVoxelCount += local.testedVoxelCount;
        for (const Int3 coordinate : local.occupiedVoxels)
            result.occupiedVoxels.push_back({volume->id(), coordinate});
        if (local.truncated || result.occupiedVoxels.size() == maximumResults) {
            result.truncated = true;
            break;
        }
    }
    return result;
}
} // namespace

MultiChunkConeCastResult
NavigationMultiChunkConeCaster::cast(std::span<const std::shared_ptr<Volume>> volumes,
                                     const Cone& cone,
                                     std::size_t maximumResults) {
    return castVolumes(volumes, cone, maximumResults);
}

MultiChunkConeCastResult
NavigationMultiChunkConeCaster::cast(std::span<const std::shared_ptr<const Volume>> volumes,
                                     const Cone& cone,
                                     std::size_t maximumResults) {
    return castVolumes(volumes, cone, maximumResults);
}

} // namespace beyond_the_stars
