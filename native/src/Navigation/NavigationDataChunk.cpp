#include <BeyondTheStars/Navigation/NavigationDataChunk.h>

#include <algorithm>
#include <array>
#include <istream>
#include <limits>
#include <ostream>
#include <unordered_set>

namespace beyond_the_stars {
namespace {

void writeU32(std::ostream& output, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        output.put(static_cast<char>(value >> shift));
}

void writeU64(std::ostream& output, std::uint64_t value) {
    for (unsigned shift = 0; shift < 64; shift += 8)
        output.put(static_cast<char>(value >> shift));
}

bool readU32(std::istream& input, std::uint32_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint32_t>(static_cast<unsigned char>(byte)) << shift;
    }
    return true;
}

bool readU64(std::istream& input, std::uint64_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 64; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(byte)) << shift;
    }
    return true;
}

} // namespace

bool NavigationDataChunk::addNavigationData(std::shared_ptr<Volume> volume) {
    if (!volume) return false;
    if (std::any_of(navigationData_.begin(), navigationData_.end(), [&](const auto& current) {
            return current->id() == volume->id();
        })) return false;
    navigationData_.push_back(std::move(volume));
    return true;
}

void NavigationDataChunk::releaseNavigationData() noexcept {
    navigationData_.clear();
    boundaryVoxels_.clear();
    boundaryLookup_.clear();
}

std::shared_ptr<const Volume> NavigationDataChunk::primaryNavigationData() const noexcept {
    return navigationData_.empty() ? nullptr : navigationData_.front();
}

std::optional<Aabb> NavigationDataChunk::bounds() const noexcept {
    if (navigationData_.empty()) return std::nullopt;
    Aabb result = navigationData_.front()->volumeBounds();
    for (std::size_t index = 1; index < navigationData_.size(); ++index) {
        const Aabb& next = navigationData_[index]->volumeBounds();
        result.min = {std::min(result.min.x, next.min.x), std::min(result.min.y, next.min.y),
                      std::min(result.min.z, next.min.z)};
        result.max = {std::max(result.max.x, next.max.x), std::max(result.max.y, next.max.y),
                      std::max(result.max.z, next.max.z)};
    }
    return result;
}

NavigationChunkUpdateResult NavigationDataChunk::replaceOccupied(
    const Aabb& area, std::span<const Int3> occupiedCoordinates) {
    NavigationChunkUpdateResult result;
    for (const auto& volume : navigationData_) {
        if (!volume || !volume->navigationBounds().intersects(area)) continue;
        std::vector<Int3> local;
        local.reserve(occupiedCoordinates.size());
        for (const Int3 coordinate : occupiedCoordinates)
            if (volume->contains(coordinate) &&
                area.intersects(volume->voxelBounds(coordinate)))
                local.push_back(coordinate);
        const std::size_t changed = volume->replaceOccupied(area, local);
        if (changed == 0) continue;
        ++result.volumesTouched;
        result.voxelsChanged += changed;
        result.hierarchyNodesTouched +=
            volume->stats().lastIncrementalHierarchyNodesTouched;
    }
    return result;
}

bool NavigationDataChunk::setBoundaryVoxels(std::vector<NavigationEdgeVoxel> voxels) {
    for (const auto& voxel : voxels)
        if (voxel.volumeIndex >= navigationData_.size() ||
            (voxel.boundaryFaces & 0xC0U) != 0) return false;
    auto previous = std::move(boundaryVoxels_);
    boundaryVoxels_ = std::move(voxels);
    if (rebuildBoundaryLookup()) return true;
    boundaryVoxels_ = std::move(previous);
    static_cast<void>(rebuildBoundaryLookup());
    return false;
}

std::size_t NavigationDataChunk::BoundaryKeyHash::operator()(const BoundaryKey& key) const noexcept {
    const std::size_t volumeHash = std::hash<std::size_t>{}(key.volumeIndex);
    const std::size_t codeHash = std::hash<SpatialCode>{}(key.spatialCode);
    return volumeHash ^ (codeHash + 0x9e3779b97f4a7c15ULL + (volumeHash << 6U) +
                         (volumeHash >> 2U));
}

const NavigationEdgeVoxel* NavigationDataChunk::boundaryVoxel(
    std::size_t volumeIndex, SpatialCode spatialCode) const noexcept {
    const auto found = boundaryLookup_.find({volumeIndex, spatialCode});
    return found == boundaryLookup_.end() ? nullptr : &boundaryVoxels_[found->second];
}

bool NavigationDataChunk::rebuildBoundaryLookup() {
    boundaryLookup_.clear();
    boundaryLookup_.reserve(boundaryVoxels_.size());
    for (std::size_t index = 0; index < boundaryVoxels_.size(); ++index)
        if (!boundaryLookup_.emplace(
                BoundaryKey{boundaryVoxels_[index].volumeIndex,
                            boundaryVoxels_[index].spatialCode}, index).second) {
            boundaryLookup_.clear();
            return false;
        }
    return true;
}

bool NavigationDataChunk::serialize(std::ostream& output) const {
    constexpr std::array<char, 8> magic{'N','3','D','C','H','N','K','1'};
    output.write(magic.data(), static_cast<std::streamsize>(magic.size()));
    writeU32(output, 2);
    if (navigationData_.size() > std::numeric_limits<std::uint32_t>::max() ||
        boundaryVoxels_.size() > std::numeric_limits<std::uint32_t>::max()) return false;
    writeU32(output, static_cast<std::uint32_t>(navigationData_.size()));
    for (const auto& volume : navigationData_)
        if (!volume || !volume->serialize(output)) return false;
    writeU32(output, static_cast<std::uint32_t>(boundaryVoxels_.size()));
    for (const auto& voxel : boundaryVoxels_) {
        if (voxel.volumeIndex > std::numeric_limits<std::uint32_t>::max() ||
            voxel.adjacentChunkVoxels.size() > std::numeric_limits<std::uint32_t>::max()) return false;
        writeU64(output, voxel.spatialCode);
        writeU32(output, static_cast<std::uint32_t>(voxel.volumeIndex));
        output.put(static_cast<char>(voxel.layer));
        output.put(static_cast<char>(voxel.navigable ? 1 : 0));
        output.put(static_cast<char>(voxel.boundaryFaces));
        writeU32(output, static_cast<std::uint32_t>(voxel.adjacentChunkVoxels.size()));
        for (const auto& adjacent : voxel.adjacentChunkVoxels) {
            writeU64(output, adjacent.volume);
            writeU64(output, adjacent.spatialCode);
        }
    }
    return static_cast<bool>(output);
}

std::optional<NavigationDataChunk> NavigationDataChunk::deserialize(
    std::istream& input, const DataChunkLimits& limits) {
    if (limits.maximumVolumes == 0 || limits.maximumBoundaryVoxels == 0 ||
        limits.maximumAdjacencyEntries == 0) return std::nullopt;
    constexpr std::array<char, 8> expected{'N','3','D','C','H','N','K','1'};
    std::array<char, 8> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    std::uint32_t version{};
    std::uint32_t volumeCount{};
    if (!input || magic != expected || !readU32(input, version) ||
        (version != 1 && version != 2) ||
        !readU32(input, volumeCount) || volumeCount > limits.maximumVolumes) return std::nullopt;

    NavigationDataChunk result;
    result.navigationData_.reserve(volumeCount);
    for (std::uint32_t index = 0; index < volumeCount; ++index) {
        BuildResult volume = Volume::deserialize(input, limits.volumeLimits);
        if (!volume || !result.addNavigationData(std::move(volume.volume))) return std::nullopt;
    }

    std::uint32_t boundaryCount{};
    if (!readU32(input, boundaryCount) || boundaryCount > limits.maximumBoundaryVoxels)
        return std::nullopt;
    std::vector<NavigationEdgeVoxel> edges;
    edges.reserve(boundaryCount);
    std::size_t adjacencyTotal{};
    for (std::uint32_t index = 0; index < boundaryCount; ++index) {
        NavigationEdgeVoxel edge;
        std::uint32_t volumeIndex{};
        std::uint32_t adjacencyCount{};
        std::uint64_t spatialCode{};
        if (!readU64(input, spatialCode) || !readU32(input, volumeIndex)) return std::nullopt;
        const int layer = input.get();
        const int navigable = input.get();
        const int faces = input.get();
        if (layer == std::char_traits<char>::eof() || navigable == std::char_traits<char>::eof() ||
            faces == std::char_traits<char>::eof() || !readU32(input, adjacencyCount) ||
            volumeIndex >= volumeCount || (static_cast<unsigned>(faces) & 0xC0U) != 0 ||
            adjacencyCount > limits.maximumAdjacencyEntries - adjacencyTotal) return std::nullopt;
        adjacencyTotal += adjacencyCount;
        edge.spatialCode = spatialCode;
        edge.volumeIndex = volumeIndex;
        edge.layer = static_cast<std::uint8_t>(layer);
        edge.navigable = navigable != 0;
        edge.boundaryFaces = static_cast<std::uint8_t>(faces);
        edge.adjacentChunkVoxels.resize(adjacencyCount);
        for (auto& adjacent : edge.adjacentChunkVoxels) {
            if (version == 2 && !readU64(input, adjacent.volume)) return std::nullopt;
            if (!readU64(input, adjacent.spatialCode)) return std::nullopt;
        }
        edges.push_back(std::move(edge));
    }
    if (!result.setBoundaryVoxels(std::move(edges))) return std::nullopt;
    return result;
}

} // namespace beyond_the_stars
