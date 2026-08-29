#include <beyond_the_stars/navigation/streaming/navigation_chunk_builder.h>

#include <beyond_the_stars/navigation/spatial/spatial_math.h>
#include <beyond_the_stars/navigation/foundation/hash_mix.h>
#include <beyond_the_stars/navigation/streaming/chunk_boundary_geometry.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace beyond_the_stars {
namespace {

struct Candidate {
    float distance{};
    ChunkBoundaryVoxel::AdjacentVoxel target{};
};

struct SpatialCell {
    std::int64_t x{};
    std::int64_t y{};
    std::int64_t z{};
    constexpr bool operator==(const SpatialCell&) const noexcept = default;
};

struct SpatialCellHash {
    [[nodiscard]] std::size_t operator()(const SpatialCell& cell) const noexcept {
        return foundation_detail::combineHash(
            foundation_detail::combineHash(
                std::hash<std::int64_t>{}(cell.x),
                std::hash<std::int64_t>{}(cell.y)),
            std::hash<std::int64_t>{}(cell.z));
    }
};

struct IndexedBoundary {
    std::size_t chunkIndex{};
    std::size_t boundaryIndex{};
    std::size_t volumeIndex{};
    Aabb bounds{};
    std::array<SpatialCell, 6> faceCells{};
};

struct alignas(64) ChunkBakeWorkerStats {
    std::size_t candidatePairsTested{};
};

Vec3 faceCenter(const Aabb& bounds, BoundaryFace face) noexcept {
    Vec3 result = bounds.center();
    switch (face) {
    case BoundaryFace::minimumX: result.x = bounds.min.x; break;
    case BoundaryFace::maximumX: result.x = bounds.max.x; break;
    case BoundaryFace::minimumY: result.y = bounds.min.y; break;
    case BoundaryFace::maximumY: result.y = bounds.max.y; break;
    case BoundaryFace::minimumZ: result.z = bounds.min.z; break;
    case BoundaryFace::maximumZ: result.z = bounds.max.z; break;
    }
    return result;
}

std::optional<SpatialCell> spatialCell(Vec3 point, float width) noexcept {
    const auto component = [width](float value) -> std::optional<std::int64_t> {
        const long double coordinate = std::floor(
            static_cast<long double>(value) /
            static_cast<long double>(width));
        constexpr long double minimumCoordinate = -9223372036854775808.0L;
        constexpr long double coordinateUpperBound = 9223372036854775808.0L;
        if (!std::isfinite(coordinate) ||
            coordinate < minimumCoordinate ||
            coordinate >= coordinateUpperBound)
            return std::nullopt;
        return static_cast<std::int64_t>(coordinate);
    };
    const auto x = component(point.x);
    const auto y = component(point.y);
    const auto z = component(point.z);
    if (!x || !y || !z) return std::nullopt;
    return SpatialCell{*x, *y, *z};
}

std::optional<SpatialCell> offsetCell(
    SpatialCell cell, int x, int y, int z) noexcept {
    const auto offset = [](std::int64_t value,
                           int delta) -> std::optional<std::int64_t> {
        if ((delta < 0 && value == std::numeric_limits<std::int64_t>::min()) ||
            (delta > 0 && value == std::numeric_limits<std::int64_t>::max()))
            return std::nullopt;
        return value + delta;
    };
    const auto shiftedX = offset(cell.x, x);
    const auto shiftedY = offset(cell.y, y);
    const auto shiftedZ = offset(cell.z, z);
    if (!shiftedX || !shiftedY || !shiftedZ) return std::nullopt;
    return SpatialCell{*shiftedX, *shiftedY, *shiftedZ};
}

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
        Int3 firstTraversable = *first;
        Int3 lastTraversable = *last;
        const Aabb& volumeBounds = volume->volumeBounds();
        const auto firstCenter = volume->voxelCenter(firstTraversable);
        const auto lastCenter = volume->voxelCenter(lastTraversable);
        if (firstCenter.x < volumeBounds.min.x) ++firstTraversable.x;
        if (firstCenter.y < volumeBounds.min.y) ++firstTraversable.y;
        if (firstCenter.z < volumeBounds.min.z) ++firstTraversable.z;
        if (lastCenter.x > volumeBounds.max.x) --lastTraversable.x;
        if (lastCenter.y > volumeBounds.max.y) --lastTraversable.y;
        if (lastCenter.z > volumeBounds.max.z) --lastTraversable.z;
        if (firstTraversable.x > lastTraversable.x ||
            firstTraversable.y > lastTraversable.y ||
            firstTraversable.z > lastTraversable.z ||
            !volumeBounds.contains(volume->voxelCenter(firstTraversable)) ||
            !volumeBounds.contains(volume->voxelCenter(lastTraversable)))
            return false;
        for (std::int32_t z = firstTraversable.z;
             z <= lastTraversable.z; ++z)
            for (std::int32_t y = firstTraversable.y;
                 y <= lastTraversable.y; ++y)
                for (std::int32_t x = firstTraversable.x;
                     x <= lastTraversable.x; ++x) {
                    std::uint8_t faces{};
                    if (x == firstTraversable.x)
                        faces |= boundaryFaceBit(BoundaryFace::minimumX);
                    if (x == lastTraversable.x)
                        faces |= boundaryFaceBit(BoundaryFace::maximumX);
                    if (y == firstTraversable.y)
                        faces |= boundaryFaceBit(BoundaryFace::minimumY);
                    if (y == lastTraversable.y)
                        faces |= boundaryFaceBit(BoundaryFace::maximumY);
                    if (z == firstTraversable.z)
                        faces |= boundaryFaceBit(BoundaryFace::minimumZ);
                    if (z == lastTraversable.z)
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
           maximumBoundaryVoxelsPerChunk > 0 && maximumNeighboursPerVoxel > 0 &&
           workerCount <= maximumWorkerCount;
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
    volumeIds.reserve(chunks.size());
    float maximumVoxelSize{};
    result.chunks.reserve(chunks.size());
    for (const auto& source : chunks) {
        if (!source || source->volumes().empty()) {
            result.message = "a source chunk is null or empty";
            return result;
        }
        auto prepared = std::make_shared<NavigationChunk>(*source);
        for (const auto& volume : prepared->volumes()) {
            if (!volume || !std::isfinite(volume->voxelSize()) ||
                volume->voxelSize() <= 0.0F ||
                !volumeIds.insert(volume->id()).second) {
                result.message =
                    "volumes must be valid and identifiers unique across chunks";
                return result;
            }
            maximumVoxelSize = std::max(maximumVoxelSize, volume->voxelSize());
        }
        if (!extractBoundaryVoxels(
                *prepared, settings.maximumBoundaryVoxelsPerChunk)) {
            result.message = "boundary voxel extraction failed";
            return result;
        }
        result.chunks.push_back(std::move(prepared));
    }

    const float bucketWidth = maximumVoxelSize +
                              settings.maximumConnectionGap;
    if (!std::isfinite(bucketWidth) || bucketWidth <= 0.0F) {
        result.message = "spatial bucket width is invalid";
        return result;
    }
    std::vector<std::vector<ChunkBoundaryVoxel>> boundariesByChunk;
    std::vector<IndexedBoundary> indexedBoundaries;
    boundariesByChunk.reserve(result.chunks.size());
    for (const auto& chunk : result.chunks)
        boundariesByChunk.push_back(chunk->boundaryVoxels());
    std::size_t totalBoundaryVoxels{};
    for (const auto& boundaries : boundariesByChunk) {
        if (boundaries.size() >
            std::numeric_limits<std::size_t>::max() - totalBoundaryVoxels) {
            result.message = "boundary voxel count exceeds addressable memory";
            return result;
        }
        totalBoundaryVoxels += boundaries.size();
    }
    indexedBoundaries.reserve(totalBoundaryVoxels);
    using BoundaryBuckets = std::unordered_map<
        SpatialCell, std::vector<std::size_t>, SpatialCellHash>;
    std::array<BoundaryBuckets, 6> faceBuckets;
    for (auto& buckets : faceBuckets)
        buckets.reserve(totalBoundaryVoxels / 3U + 1U);
    constexpr std::array boundaryFaces{
        BoundaryFace::minimumX, BoundaryFace::maximumX,
        BoundaryFace::minimumY, BoundaryFace::maximumY,
        BoundaryFace::minimumZ, BoundaryFace::maximumZ};
    for (std::size_t chunkIndex = 0; chunkIndex < result.chunks.size();
         ++chunkIndex) {
        const auto& volumes = result.chunks[chunkIndex]->volumes();
        const auto& boundaries = boundariesByChunk[chunkIndex];
        for (std::size_t boundaryIndex = 0;
             boundaryIndex < boundaries.size(); ++boundaryIndex) {
            const auto& boundary = boundaries[boundaryIndex];
            if (boundary.volumeIndex >= volumes.size()) {
                result.message = "boundary voxel references an invalid volume";
                return result;
            }
            const Aabb bounds = volumes[boundary.volumeIndex]->voxelBounds(
                spatialDecode(boundary.spatialCode));
            const std::size_t index = indexedBoundaries.size();
            IndexedBoundary indexed{
                chunkIndex, boundaryIndex, boundary.volumeIndex, bounds, {}};
            for (std::size_t faceIndex = 0;
                 faceIndex < boundaryFaces.size(); ++faceIndex) {
                if (!boundary.on(boundaryFaces[faceIndex])) continue;
                const auto cell = spatialCell(
                    faceCenter(bounds, boundaryFaces[faceIndex]), bucketWidth);
                if (!cell) {
                    result.message =
                        "boundary face exceeds the spatial-index range";
                    return result;
                }
                indexed.faceCells[faceIndex] = *cell;
            }
            indexedBoundaries.push_back(indexed);
            for (std::size_t faceIndex = 0;
                 faceIndex < boundaryFaces.size(); ++faceIndex)
                if (boundary.on(boundaryFaces[faceIndex]))
                    faceBuckets[faceIndex][indexed.faceCells[faceIndex]]
                        .push_back(index);
        }
    }
    for (const auto& buckets : faceBuckets)
        result.stats.spatialBuckets += buckets.size();

    constexpr std::size_t boundariesPerAutomaticWorker{256};
    const std::size_t workloadWorkerCount = indexedBoundaries.empty()
        ? 1U
        : 1U + (indexedBoundaries.size() - 1U) /
                   boundariesPerAutomaticWorker;
    const std::size_t hardwareWorkerCount = std::max<std::size_t>(
        1U, static_cast<std::size_t>(
                std::thread::hardware_concurrency()));
    const std::size_t automaticWorkerCount = std::min({
        NavigationChunkBuildSettings::maximumWorkerCount,
        hardwareWorkerCount,
        workloadWorkerCount});
    const std::size_t requestedWorkerCount = settings.workerCount == 0
        ? automaticWorkerCount
        : settings.workerCount;
    const std::size_t workerCount = std::min(
        requestedWorkerCount, indexedBoundaries.size());
    result.stats.workersUsed = workerCount;
    std::atomic_size_t nextSource{};
    std::atomic_bool workerFailed{};
    std::vector<ChunkBakeWorkerStats> workerStats(workerCount);

    const auto runWorker = [&](std::size_t workerIndex) noexcept {
        try {
            std::vector<Candidate> candidates;
            std::unordered_set<std::size_t> visitedTargets;
            candidates.reserve(16);
            visitedTargets.reserve(64);
            constexpr std::size_t workBatchSize{32};
            while (!workerFailed.load(std::memory_order_relaxed)) {
                const std::size_t firstSource = nextSource.fetch_add(
                    workBatchSize, std::memory_order_relaxed);
                if (firstSource >= indexedBoundaries.size()) break;
                const std::size_t sourceEnd = std::min(
                    firstSource + workBatchSize, indexedBoundaries.size());
                for (std::size_t sourceIndex = firstSource;
                     sourceIndex < sourceEnd; ++sourceIndex) {
                    candidates.clear();
                    visitedTargets.clear();
                    const IndexedBoundary& sourceReference =
                        indexedBoundaries[sourceIndex];
                    auto& source =
                        boundariesByChunk[sourceReference.chunkIndex]
                                         [sourceReference.boundaryIndex];
                    const auto& sourceVolume =
                        result.chunks[sourceReference.chunkIndex]
                            ->volumes()[sourceReference.volumeIndex];
                    for (std::size_t faceIndex = 0;
                         faceIndex < boundaryFaces.size(); ++faceIndex) {
                        if (!source.on(boundaryFaces[faceIndex])) continue;
                        const auto& oppositeBuckets =
                            faceBuckets[faceIndex ^ 1U];
                        for (int z = -1; z <= 1; ++z) {
                            for (int y = -1; y <= 1; ++y) {
                                for (int x = -1; x <= 1; ++x) {
                                    const auto cell = offsetCell(
                                        sourceReference.faceCells[faceIndex],
                                        x, y, z);
                                    if (!cell) continue;
                                    const auto bucket =
                                        oppositeBuckets.find(*cell);
                                    if (bucket == oppositeBuckets.end())
                                        continue;
                                    for (const std::size_t targetIndex :
                                         bucket->second) {
                                        if (!visitedTargets.insert(
                                                targetIndex).second)
                                            continue;
                                        const IndexedBoundary& targetReference =
                                            indexedBoundaries[targetIndex];
                                        const auto& target =
                                            boundariesByChunk[
                                                targetReference.chunkIndex]
                                                [targetReference.boundaryIndex];
                                        const auto& targetVolume =
                                            result.chunks[
                                                targetReference.chunkIndex]
                                                ->volumes()[
                                                    targetReference.volumeIndex];
                                        if (sourceVolume->id() ==
                                                targetVolume->id() ||
                                            boxDistance(
                                                sourceVolume->volumeBounds(),
                                                targetVolume->volumeBounds()) >
                                                settings.maximumConnectionGap)
                                            continue;
                                        ++workerStats[workerIndex]
                                              .candidatePairsTested;
                                        const float faceAlignmentTolerance =
                                            settings.maximumConnectionGap +
                                            std::max(
                                                sourceVolume->voxelSize(),
                                                targetVolume->voxelSize());
                                        const bool facesOverlap =
                                            detail::oppositeBoundaryFacesOverlap(
                                                source,
                                                sourceReference.bounds,
                                                target,
                                                targetReference.bounds,
                                                faceAlignmentTolerance);
                                        if (!facesOverlap)
                                            continue;
                                        candidates.push_back(
                                            {boxDistance(
                                                 sourceReference.bounds,
                                                 targetReference.bounds),
                                             {targetVolume->id(),
                                              target.spatialCode}});
                                    }
                                }
                            }
                        }
                    }
                    std::sort(
                        candidates.begin(), candidates.end(), candidateLess);
                    candidates.erase(
                        std::unique(
                            candidates.begin(), candidates.end(),
                            [](const Candidate& first,
                               const Candidate& second) {
                                return first.target == second.target;
                            }),
                        candidates.end());
                    if (candidates.size() >
                        settings.maximumNeighboursPerVoxel)
                        candidates.resize(
                            settings.maximumNeighboursPerVoxel);
                    source.adjacentChunkVoxels.clear();
                    source.adjacentChunkVoxels.reserve(candidates.size());
                    for (const Candidate& candidate : candidates)
                        source.adjacentChunkVoxels.push_back(candidate.target);
                }
            }
        } catch (...) {
            workerFailed.store(true, std::memory_order_relaxed);
        }
    };

    if (workerCount == 1) {
        runWorker(0);
    } else if (workerCount > 1) {
        try {
            std::vector<std::jthread> workers;
            workers.reserve(workerCount);
            for (std::size_t worker = 0; worker < workerCount; ++worker)
                workers.emplace_back(runWorker, worker);
        } catch (...) {
            result.message = "chunk topology workers could not be started";
            return result;
        }
    }
    if (workerFailed.load(std::memory_order_relaxed)) {
        result.message = "chunk topology worker failed";
        return result;
    }
    for (const auto& stats : workerStats)
        result.stats.candidatePairsTested += stats.candidatePairsTested;
    for (std::size_t chunkIndex = 0; chunkIndex < result.chunks.size();
         ++chunkIndex) {
        if (!result.chunks[chunkIndex]->setBoundaryVoxels(
                std::move(boundariesByChunk[chunkIndex]))) {
            result.message = "prepared boundary metadata is invalid";
            return result;
        }
    }

    result.stats.chunks = result.chunks.size();
    result.stats.chunksEvaluated = result.chunks.size();
    result.stats.chunksRebuilt = result.chunks.size();
    for (const auto& chunk : result.chunks) {
        result.stats.volumes += chunk->volumes().size();
        result.stats.boundaryVoxels += chunk->boundaryVoxels().size();
        for (const auto& boundary : chunk->boundaryVoxels())
            result.stats.connections += boundary.adjacentChunkVoxels.size();
    }
    return result;
}

} // namespace beyond_the_stars
