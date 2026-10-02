#include <rgn/framework/hashing/hash_mix.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/persistence/little_endian_io.h>
#include <rgn/world/streaming/navigation_chunk.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <istream>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <span>
#include <utility>
#include <vector>

namespace rgn {
namespace {
constexpr std::array<char, 8> currentMagic{'R', 'G', 'N', 'C', 'H', 'K', '0', '1'};
// Read-only compatibility with archives published before the product rename.
constexpr std::array<char, 8> previousProductMagic{'B', 'T', 'S', 'C', 'H', 'K', '0', '1'};
constexpr std::array<char, 8> legacyMagic{'N', '3', 'D', 'C', 'H', 'N', 'K', '1'};
constexpr std::uint32_t currentVersion = 2;
} // namespace

bool NavigationChunk::addVolume(std::shared_ptr<Volume> volume) {
    if (!volume)
        return false;
    if (std::any_of(volumes_.begin(), volumes_.end(), [&](const auto& current) {
            return current->id() == volume->id();
        }))
        return false;
    volumes_.push_back(std::move(volume));
    return true;
}

void NavigationChunk::clearVolumes() noexcept {
    volumes_.clear();
    boundaryVoxels_.clear();
    boundaryLookup_.clear();
}

std::shared_ptr<const Volume> NavigationChunk::primaryVolume() const noexcept {
    return volumes_.empty() ? nullptr : volumes_.front();
}

std::optional<Aabb> NavigationChunk::bounds() const noexcept {
    if (volumes_.empty())
        return std::nullopt;
    Aabb result = volumes_.front()->volumeBounds();
    for (std::size_t index = 1; index < volumes_.size(); ++index) {
        const Aabb& next = volumes_[index]->volumeBounds();
        result.min = {std::min(result.min.x, next.min.x),
                      std::min(result.min.y, next.min.y),
                      std::min(result.min.z, next.min.z)};
        result.max = {std::max(result.max.x, next.max.x),
                      std::max(result.max.y, next.max.y),
                      std::max(result.max.z, next.max.z)};
    }
    return result;
}

NavigationChunkUpdateResult
NavigationChunk::replaceOccupied(const Aabb& area, std::span<const Int3> occupiedCoordinates) {
    NavigationChunkUpdateResult result;
    for (const auto& volume : volumes_) {
        if (!volume || !volume->navigationBounds().intersects(area))
            continue;
        std::vector<Int3> local;
        local.reserve(occupiedCoordinates.size());
        for (const Int3 coordinate : occupiedCoordinates)
            if (volume->contains(coordinate) && area.intersects(volume->voxelBounds(coordinate)))
                local.push_back(coordinate);
        const std::size_t changed = volume->replaceOccupied(area, local);
        if (changed == 0)
            continue;
        ++result.volumesTouched;
        result.voxelsChanged += changed;
        result.hierarchyNodesTouched += volume->stats().lastIncrementalHierarchyNodesTouched;
    }
    return result;
}

bool NavigationChunk::setBoundaryVoxels(std::vector<ChunkBoundaryVoxel> voxels) {
    for (const auto& voxel : voxels)
        if (voxel.volumeIndex >= volumes_.size() || (voxel.boundaryFaces & 0xC0U) != 0)
            return false;
    auto previous = std::move(boundaryVoxels_);
    boundaryVoxels_ = std::move(voxels);
    if (rebuildBoundaryLookup())
        return true;
    boundaryVoxels_ = std::move(previous);
    static_cast<void>(rebuildBoundaryLookup());
    return false;
}

std::size_t NavigationChunk::BoundaryKeyHash::operator()(const BoundaryKey& key) const noexcept {
    const std::size_t volumeHash = std::hash<std::size_t>{}(key.volumeIndex);
    const std::size_t codeHash = std::hash<SpatialCode>{}(key.spatialCode);
    return foundation_detail::combineHash(volumeHash, codeHash);
}

const ChunkBoundaryVoxel* NavigationChunk::boundaryVoxel(std::size_t volumeIndex,
                                                         SpatialCode spatialCode) const noexcept {
    const auto found = boundaryLookup_.find({volumeIndex, spatialCode});
    return found == boundaryLookup_.end() ? nullptr : &boundaryVoxels_[found->second];
}

bool NavigationChunk::rebuildBoundaryLookup() {
    boundaryLookup_.clear();
    boundaryLookup_.reserve(boundaryVoxels_.size());
    for (std::size_t index = 0; index < boundaryVoxels_.size(); ++index)
        if (!boundaryLookup_
                 .emplace(BoundaryKey{boundaryVoxels_[index].volumeIndex,
                                      boundaryVoxels_[index].spatialCode},
                          index)
                 .second) {
            boundaryLookup_.clear();
            return false;
        }
    return true;
}

bool NavigationChunk::serialize(std::ostream& output) const {
    detail::LittleEndianWriter writer(output);
    if (!writer.bytes(currentMagic) || !writer.u32(currentVersion)
        || !writer.count(volumes_.size()))
        return false;
    for (const auto& volume : volumes_)
        if (!volume || !volume->serialize(output))
            return false;
    if (!writer.count(boundaryVoxels_.size()))
        return false;
    for (const auto& voxel : boundaryVoxels_) {
        if (voxel.volumeIndex > std::numeric_limits<std::uint32_t>::max()
            || !writer.u64(voxel.spatialCode)
            || !writer.u32(static_cast<std::uint32_t>(voxel.volumeIndex)) || !writer.u8(voxel.layer)
            || !writer.u8(static_cast<std::uint8_t>(voxel.navigable ? 1 : 0))
            || !writer.u8(voxel.boundaryFaces) || !writer.count(voxel.adjacentChunkVoxels.size()))
            return false;
        for (const auto& adjacent : voxel.adjacentChunkVoxels) {
            if (!writer.u64(adjacent.volume) || !writer.u64(adjacent.spatialCode))
                return false;
        }
    }
    return writer.valid();
}

std::optional<NavigationChunk> NavigationChunk::deserialize(std::istream& input,
                                                            const NavigationChunkLimits& limits) {
    if (limits.maximumVolumes == 0 || limits.maximumBoundaryVoxels == 0
        || limits.maximumAdjacencyEntries == 0)
        return std::nullopt;
    detail::LittleEndianReader reader(input);
    std::array<char, 8> magic{};
    std::uint32_t version{};
    std::uint32_t volumeCount{};
    if (!reader.bytes(magic))
        return std::nullopt;
    const bool currentFormat = magic == currentMagic || magic == previousProductMagic;
    const bool legacyFormat = magic == legacyMagic;
    if ((!currentFormat && !legacyFormat) || !reader.u32(version)
        || (currentFormat && version != currentVersion)
        || (legacyFormat && version != 1 && version != currentVersion) || !reader.u32(volumeCount)
        || volumeCount > limits.maximumVolumes)
        return std::nullopt;

    NavigationChunk result;
    result.volumes_.reserve(volumeCount);
    for (std::uint32_t index = 0; index < volumeCount; ++index) {
        BuildResult volume = Volume::deserialize(input, limits.volumeLimits);
        if (!volume || !result.addVolume(std::move(volume.volume)))
            return std::nullopt;
    }

    std::uint32_t boundaryCount{};
    if (!reader.u32(boundaryCount) || boundaryCount > limits.maximumBoundaryVoxels)
        return std::nullopt;
    std::vector<ChunkBoundaryVoxel> edges;
    edges.reserve(boundaryCount);
    std::size_t adjacencyTotal{};
    for (std::uint32_t index = 0; index < boundaryCount; ++index) {
        ChunkBoundaryVoxel edge;
        std::uint32_t volumeIndex{};
        std::uint32_t adjacencyCount{};
        std::uint64_t spatialCode{};
        std::uint8_t layer{};
        std::uint8_t navigable{};
        std::uint8_t faces{};
        if (!reader.u64(spatialCode) || !reader.u32(volumeIndex) || !reader.u8(layer)
            || !reader.u8(navigable) || !reader.u8(faces) || !reader.u32(adjacencyCount)
            || volumeIndex >= volumeCount || (faces & 0xC0U) != 0
            || adjacencyCount > limits.maximumAdjacencyEntries - adjacencyTotal)
            return std::nullopt;
        adjacencyTotal += adjacencyCount;
        edge.spatialCode = spatialCode;
        edge.volumeIndex = volumeIndex;
        edge.layer = layer;
        edge.navigable = navigable != 0;
        edge.boundaryFaces = faces;
        edge.adjacentChunkVoxels.resize(adjacencyCount);
        for (auto& adjacent : edge.adjacentChunkVoxels) {
            if (version == currentVersion && !reader.u64(adjacent.volume))
                return std::nullopt;
            if (!reader.u64(adjacent.spatialCode))
                return std::nullopt;
        }
        edges.push_back(std::move(edge));
    }
    if (!result.setBoundaryVoxels(std::move(edges)))
        return std::nullopt;
    return result;
}

} // namespace rgn
