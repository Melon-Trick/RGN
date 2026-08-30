#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/spatial/spatial_math.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk_builder.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <memory>
#include <span>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

bool chunksAreNeighbours(const NavigationChunk& chunk,
                         const std::vector<std::shared_ptr<Volume>>& referenceVolumes,
                         float maximumGap) noexcept {
    for (const auto& volume : chunk.volumes())
        for (const auto& reference : referenceVolumes)
            if (volume && reference
                && boxDistance(volume->volumeBounds(), reference->volumeBounds()) <= maximumGap)
                return true;
    return false;
}

} // namespace

NavigationChunkBuildResult NavigationChunkBuilder::prepareIncremental(
    std::span<const std::shared_ptr<NavigationChunk>> preparedChunks,
    std::span<const NavigationChunkReplacement> replacements,
    const NavigationChunkBuildSettings& settings) {
    NavigationChunkBuildResult result;
    if (!settings.valid()) {
        result.message = "invalid chunk build settings";
        return result;
    }
    if (preparedChunks.empty() || replacements.empty()) {
        result.message = "prepared chunks and replacements are required";
        return result;
    }

    std::vector<std::shared_ptr<NavigationChunk>> finalChunks(preparedChunks.begin(),
                                                              preparedChunks.end());
    std::vector<bool> changed(preparedChunks.size(), false);
    std::vector<std::shared_ptr<Volume>> changedVolumes;
    std::unordered_set<std::size_t> replacementIndices;
    replacementIndices.reserve(replacements.size());
    for (const auto& replacement : replacements) {
        if (replacement.index >= preparedChunks.size() || !replacement.chunk
            || replacement.chunk->volumes().empty()
            || !replacementIndices.insert(replacement.index).second) {
            result.message = "chunk replacements are invalid or duplicated";
            return result;
        }
        const auto& previous = preparedChunks[replacement.index];
        if (!previous || previous->volumes().empty()) {
            result.message = "the existing chunk set is invalid";
            return result;
        }
        for (const auto& volume : previous->volumes()) {
            if (!volume) {
                result.message = "the existing chunk set is invalid";
                return result;
            }
            changedVolumes.push_back(volume);
        }
        for (const auto& volume : replacement.chunk->volumes())
            changedVolumes.push_back(volume);
        finalChunks[replacement.index] = replacement.chunk;
        changed[replacement.index] = true;
    }

    std::unordered_set<VolumeId> volumeIds;
    for (const auto& chunk : finalChunks) {
        if (!chunk || chunk->volumes().empty()) {
            result.message = "the resulting chunk set is invalid";
            return result;
        }
        for (const auto& volume : chunk->volumes()) {
            if (!volume || !std::isfinite(volume->voxelSize()) || volume->voxelSize() <= 0.0F
                || !volumeIds.insert(volume->id()).second) {
                result.message = "volume identifiers must remain unique after replacement";
                return result;
            }
        }
    }

    std::vector<bool> rebuilt(finalChunks.size(), false);
    std::vector<std::shared_ptr<Volume>> rebuiltVolumes;
    std::size_t rebuiltCount{};
    for (std::size_t index = 0; index < finalChunks.size(); ++index) {
        rebuilt[index] = changed[index]
                         || chunksAreNeighbours(
                             *finalChunks[index], changedVolumes, settings.maximumConnectionGap);
        if (!rebuilt[index])
            continue;
        ++rebuiltCount;
        for (const auto& volume : finalChunks[index]->volumes())
            rebuiltVolumes.push_back(volume);
    }

    // This context ring is evaluated but not published. It ensures every
    // rebuilt source sees all possible targets before top-N truncation.
    std::vector<std::size_t> contextIndices;
    std::vector<std::shared_ptr<NavigationChunk>> contextSources;
    contextIndices.reserve(finalChunks.size());
    contextSources.reserve(finalChunks.size());
    for (std::size_t index = 0; index < finalChunks.size(); ++index) {
        if (!rebuilt[index]
            && !chunksAreNeighbours(
                *finalChunks[index], rebuiltVolumes, settings.maximumConnectionGap))
            continue;
        contextIndices.push_back(index);
        contextSources.push_back(finalChunks[index]);
    }

    NavigationChunkBuildResult contextBuild = prepare(contextSources, settings);
    if (!contextBuild)
        return contextBuild;

    result.chunks = std::move(finalChunks);
    for (std::size_t localIndex = 0; localIndex < contextIndices.size(); ++localIndex) {
        const std::size_t globalIndex = contextIndices[localIndex];
        if (rebuilt[globalIndex])
            result.chunks[globalIndex] = std::move(contextBuild.chunks[localIndex]);
    }
    result.stats = contextBuild.stats;
    result.stats.chunks = result.chunks.size();
    result.stats.chunksEvaluated = contextIndices.size();
    result.stats.chunksRebuilt = rebuiltCount;
    result.stats.chunksReused = result.chunks.size() - rebuiltCount;
    return result;
}

} // namespace beyond_the_stars
