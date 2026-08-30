#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/runtime/streaming/chunk_world_assembler.h>
#include <beyond_the_stars/navigation/spatial/spatial_math.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <tuple>
#include <unordered_map>

namespace beyond_the_stars::detail {
namespace {

std::uint8_t actualBoundaryFaces(const Volume& volume, Int3 coordinate) noexcept {
    if (!volume.contains(coordinate))
        return 0;
    const Int3 dimensions = volume.dimensions();
    std::uint8_t faces{};
    if (coordinate.x == 0)
        faces |= boundaryFaceBit(BoundaryFace::minimumX);
    if (coordinate.x == dimensions.x - 1)
        faces |= boundaryFaceBit(BoundaryFace::maximumX);
    if (coordinate.y == 0)
        faces |= boundaryFaceBit(BoundaryFace::minimumY);
    if (coordinate.y == dimensions.y - 1)
        faces |= boundaryFaceBit(BoundaryFace::maximumY);
    if (coordinate.z == 0)
        faces |= boundaryFaceBit(BoundaryFace::minimumZ);
    if (coordinate.z == dimensions.z - 1)
        faces |= boundaryFaceBit(BoundaryFace::maximumZ);
    return faces;
}

} // namespace

std::optional<ChunkWorldAssembly>
assembleChunkWorld(std::span<const std::shared_ptr<NavigationChunk>> chunks,
                   float maximumPortalGap) {
    if (!std::isfinite(maximumPortalGap) || maximumPortalGap < 0.0F)
        return std::nullopt;
    ChunkWorldAssembly result;
    std::unordered_map<VolumeId, std::shared_ptr<Volume>> volumes;
    for (const auto& chunk : chunks) {
        if (!chunk || chunk->volumes().empty())
            return std::nullopt;
        for (const auto& volume : chunk->volumes()) {
            if (!volume || volume->id() == 0 || !volumes.emplace(volume->id(), volume).second)
                return std::nullopt;
        }
    }

    result.volumes.reserve(volumes.size());
    for (const auto& [id, volume] : volumes) {
        static_cast<void>(id);
        result.volumes.push_back(volume);
    }
    std::sort(result.volumes.begin(), result.volumes.end(), [](const auto& lhs, const auto& rhs) {
        return lhs->id() < rhs->id();
    });

    using PortalKey = std::tuple<VolumeId, SpatialCode, VolumeId, SpatialCode>;
    std::set<PortalKey> unique;
    for (const auto& chunk : chunks) {
        for (const ChunkBoundaryVoxel& boundary : chunk->boundaryVoxels()) {
            if (!boundary.navigable)
                continue;
            if (boundary.volumeIndex >= chunk->volumes().size())
                return std::nullopt;
            const auto& local = chunk->volumes()[boundary.volumeIndex];
            const Int3 localVoxel = spatialDecode(boundary.spatialCode);
            const std::uint8_t localFaces = actualBoundaryFaces(*local, localVoxel);
            if (boundary.boundaryFaces == 0
                || (boundary.boundaryFaces & localFaces) != boundary.boundaryFaces
                || !local->traversable(localVoxel))
                return std::nullopt;

            for (const auto& adjacent : boundary.adjacentChunkVoxels) {
                if (adjacent.volume == 0)
                    return std::nullopt;
                const auto remote = volumes.find(adjacent.volume);
                if (remote == volumes.end())
                    continue;
                if (remote->first == local->id())
                    return std::nullopt;
                const Int3 remoteVoxel = spatialDecode(adjacent.spatialCode);
                if (actualBoundaryFaces(*remote->second, remoteVoxel) == 0
                    || !remote->second->traversable(remoteVoxel)
                    || boxDistance(local->voxelBounds(localVoxel),
                                   remote->second->voxelBounds(remoteVoxel))
                           > maximumPortalGap)
                    return std::nullopt;
                if (!unique
                         .emplace(
                             local->id(), boundary.spatialCode, remote->first, adjacent.spatialCode)
                         .second)
                    continue;
                result.portals.push_back({local->id(),
                                          remote->first,
                                          local->voxelCenter(localVoxel),
                                          remote->second->voxelCenter(remoteVoxel),
                                          0.0F,
                                          0});
            }
        }
    }
    return result;
}

} // namespace beyond_the_stars::detail
