#include <BeyondTheStars/Navigation/Streaming/NavigationChunkBuilder.h>

#include <BeyondTheStars/Navigation/NavigationUtils.h>
#include <BeyondTheStars/Navigation/Streaming/ChunkBoundaryGeometry.h>

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

namespace beyond_the_stars {
namespace {

struct Candidate {
    float distance{};
    ChunkBoundaryVoxel::AdjacentVoxel target{};
};

bool extractBoundaryVoxels(
    NavigationChunk& chunk, std::size_t maximumBoundaryVoxels) {
    std::vector<ChunkBoundaryVoxel> result;
    const auto& volumes = chunk.volumes();
    for (std::size_t volumeIndex = 0; volumeIndex < volumes.size(); ++volumeIndex) {
        const auto& volume = volumes[volumeIndex];
        if (!volume) return false;
        const float epsilon = std::max(
            volume->voxelSize() * 1.0e-4F, 1.0e-6F);
        const Vec3 inset{epsilon, epsilon, epsilon};
        const auto first = volume->worldToVoxel(
            volume->volumeBounds().min + inset);
        const auto last = volume->worldToVoxel(
            volume->volumeBounds().max - inset);
        if (!first || !last) return false;
        for (std::int32_t z = first->z; z <= last->z; ++z)
            for (std::int32_t y = first->y; y <= last->y; ++y)
                for (std::int32_t x = first->x; x <= last->x; ++x) {
                    std::uint8_t faces{};
                    if (x == first->x)
                        faces |= boundaryFaceBit(BoundaryFace::minimumX);
                    if (x == last->x)
                        faces |= boundaryFaceBit(BoundaryFace::maximumX);
                    if (y == first->y)
                        faces |= boundaryFaceBit(BoundaryFace::minimumY);
                    if (y == last->y)
                        faces |= boundaryFaceBit(BoundaryFace::maximumY);
                    if (z == first->z)
                        faces |= boundaryFaceBit(BoundaryFace::minimumZ);
                    if (z == last->z)
                        faces |= boundaryFaceBit(BoundaryFace::maximumZ);
                    const Int3 coordinate{x, y, z};
                    if (faces == 0 || !volume->traversable(coordinate)) continue;
                    if (result.size() == maximumBoundaryVoxels) return false;
                    result.push_back(
                        {spatialEncode(coordinate), volumeIndex, 0, {}, true,
                         faces});
                }
    }
    return chunk.setBoundaryVoxels(std::move(result));
}

bool candidateLess(const Candidate& first, const Candidate& second) noexcept {
    if (first.distance != second.distance) return first.distance < second.distance;
    if (first.target.volume != second.target.volume)
        return first.target.volume < second.target.volume;
    return first.target.spatialCode < second.target.spatialCode;
}

} // namespace

bool NavigationChunkBuildSettings::valid() const noexcept {
    return std::isfinite(maximumConnectionGap) && maximumConnectionGap >= 0.0F &&
           maximumBoundaryVoxelsPerChunk > 0 && maximumNeighboursPerVoxel > 0;
}

std::shared_ptr<NavigationChunk> NavigationChunkBuilder::fromPartitions(
    const PartitionedVolumeBuildResult& partitions) {
    if (!partitions) return {};
    auto chunk = std::make_shared<NavigationChunk>();
    for (const auto& partition : partitions.partitions)
        if (!partition || !chunk->addVolume(partition.volume)) return {};
    return chunk;
}

NavigationChunkBuildResult NavigationChunkBuilder::prepare(
    std::span<const std::shared_ptr<NavigationChunk>> chunks,
    const NavigationChunkBuildSettings& settings) {
    NavigationChunkBuildResult result;
    if (!settings.valid()) {
        result.message = "invalid chunk build settings";
        return result;
    }
    if (chunks.empty()) {
        result.message = "at least one chunk is required";
        return result;
    }

    std::unordered_set<VolumeId> volumeIds;
    result.chunks.reserve(chunks.size());
    for (const auto& source : chunks) {
        if (!source || source->volumes().empty()) {
            result.message = "a source chunk is null or empty";
            return result;
        }
        auto prepared = std::make_shared<NavigationChunk>(*source);
        for (const auto& volume : prepared->volumes()) {
            if (!volume || !volumeIds.insert(volume->id()).second) {
                result.message = "volume identifiers must be unique across chunks";
                return result;
            }
        }
        if (!extractBoundaryVoxels(
                *prepared, settings.maximumBoundaryVoxelsPerChunk)) {
            result.message = "boundary voxel extraction failed";
            return result;
        }
        result.chunks.push_back(std::move(prepared));
    }

    std::vector<std::optional<Aabb>> chunkBounds;
    chunkBounds.reserve(result.chunks.size());
    for (const auto& chunk : result.chunks) chunkBounds.push_back(chunk->bounds());

    for (std::size_t chunkIndex = 0; chunkIndex < result.chunks.size(); ++chunkIndex) {
        auto boundaries = result.chunks[chunkIndex]->boundaryVoxels();
        const auto& sourceVolumes = result.chunks[chunkIndex]->volumes();
        for (auto& source : boundaries) {
            if (source.volumeIndex >= sourceVolumes.size()) {
                result.message = "boundary voxel references an invalid source volume";
                return result;
            }
            const auto& sourceVolume = sourceVolumes[source.volumeIndex];
            const Aabb sourceBounds = sourceVolume->voxelBounds(
                spatialDecode(source.spatialCode));
            std::vector<Candidate> candidates;
            for (std::size_t targetChunkIndex = 0;
                 targetChunkIndex < result.chunks.size(); ++targetChunkIndex) {
                if (targetChunkIndex != chunkIndex &&
                    (!chunkBounds[chunkIndex] || !chunkBounds[targetChunkIndex] ||
                     boxDistance(*chunkBounds[chunkIndex],
                                 *chunkBounds[targetChunkIndex]) >
                         settings.maximumConnectionGap))
                    continue;
                const auto& targetChunk = result.chunks[targetChunkIndex];
                const auto& targetVolumes = targetChunk->volumes();
                for (const auto& target : targetChunk->boundaryVoxels()) {
                    if (target.volumeIndex >= targetVolumes.size()) {
                        result.message =
                            "boundary voxel references an invalid target volume";
                        return result;
                    }
                    const auto& targetVolume = targetVolumes[target.volumeIndex];
                    if (sourceVolume->id() == targetVolume->id()) continue;
                    const Aabb targetBounds = targetVolume->voxelBounds(
                        spatialDecode(target.spatialCode));
                    // Independently built partitions may have differently centred
                    // power-of-two grids. The source-volume broad phase still
                    // enforces maximumConnectionGap; this extra tolerance only
                    // absorbs boundary-cell quantisation at a valid seam.
                    const float faceAlignmentTolerance =
                        settings.maximumConnectionGap +
                        std::max(sourceVolume->voxelSize(),
                                 targetVolume->voxelSize());
                    if (!detail::oppositeBoundaryFacesOverlap(
                            source, sourceBounds, target, targetBounds,
                            faceAlignmentTolerance))
                        continue;
                    candidates.push_back(
                        {boxDistance(sourceBounds, targetBounds),
                         {targetVolume->id(), target.spatialCode}});
                }
            }
            std::sort(candidates.begin(), candidates.end(), candidateLess);
            candidates.erase(
                std::unique(candidates.begin(), candidates.end(),
                            [](const Candidate& first, const Candidate& second) {
                                return first.target == second.target;
                            }),
                candidates.end());
            if (candidates.size() > settings.maximumNeighboursPerVoxel)
                candidates.resize(settings.maximumNeighboursPerVoxel);
            source.adjacentChunkVoxels.clear();
            source.adjacentChunkVoxels.reserve(candidates.size());
            for (const Candidate& candidate : candidates)
                source.adjacentChunkVoxels.push_back(candidate.target);
        }
        if (!result.chunks[chunkIndex]->setBoundaryVoxels(
                std::move(boundaries))) {
            result.message = "prepared boundary metadata is invalid";
            return result;
        }
    }

    result.stats.chunks = result.chunks.size();
    for (const auto& chunk : result.chunks) {
        result.stats.volumes += chunk->volumes().size();
        result.stats.boundaryVoxels += chunk->boundaryVoxels().size();
        for (const auto& boundary : chunk->boundaryVoxels())
            result.stats.connections += boundary.adjacentChunkVoxels.size();
    }
    return result;
}

} // namespace beyond_the_stars
