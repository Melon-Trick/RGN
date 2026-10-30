#include <rgn/engine/persistence/navigation_world_archive.h>
#include <rgn/engine/streaming/navigation_streaming_system.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/persistence/little_endian_io.h>
#include <rgn/world/streaming/navigation_chunk.h>
#include <rgn/world/streaming/navigation_chunk_builder.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ios>
#include <istream>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rgn {
namespace {
constexpr std::array<char, 8> currentMagic{'R', 'G', 'N', 'W', 'L', 'D', '0', '1'};
// Read-only compatibility with archives published before the product rename.
constexpr std::array<char, 8> previousProductMagic{'B', 'T', 'S', 'W', 'L', 'D', '0', '1'};
constexpr std::array<char, 8> legacyMagic{'B', 'T', 'S', 'N', 'A', 'V', 'W', '1'};
constexpr std::uint32_t currentVersion = 1;
constexpr std::uint32_t byteOrderMarker = 0x01020304U;

std::uint32_t checksum(std::string_view bytes) noexcept {
    std::uint32_t result = 0xFFFFFFFFU;
    for (const char byte : bytes) {
        result ^= static_cast<unsigned char>(byte);
        for (int bit = 0; bit < 8; ++bit)
            result = (result >> 1U) ^ (0xEDB88320U & (0U - (result & 1U)));
    }
    return ~result;
}

} // namespace

bool NavigationWorldChunkRecord::valid() const noexcept {
    return id != 0 && estimatedBytes > 0 && data && data->bounds().has_value();
}

bool NavigationWorldDelta::valid() const noexcept {
    if (sequence == 0 || chunk == 0 || !bounds.valid())
        return false;
    for (const Int3 coordinate : occupiedCoordinates)
        if (coordinate.x < 0 || coordinate.y < 0 || coordinate.z < 0)
            return false;
    return true;
}

bool NavigationWorldArchiveLimits::valid() const noexcept {
    return maximumArchiveBytes > 0 && maximumChunks > 0 && maximumDeltas > 0
           && maximumDeltaVoxels > 0 && chunkLimits.maximumVolumes > 0;
}

bool NavigationWorldArchive::addChunk(NavigationWorldChunkRecord chunk) {
    if (!chunk.valid() || std::any_of(chunks_.begin(), chunks_.end(), [&](const auto& current) {
            return current.id == chunk.id;
        }))
        return false;
    chunks_.push_back(std::move(chunk));
    return true;
}

std::optional<NavigationChunkBuildStats>
NavigationWorldArchive::addGeneratedChunks(std::vector<NavigationWorldChunkRecord> chunks,
                                           const NavigationChunkBuildSettings& settings) {
    // Generated topology must see the complete world in one batch. Appending a
    // second batch would either miss cross-batch portals or rewrite raw topology.
    if (chunks.empty() || !chunks_.empty())
        return std::nullopt;
    std::unordered_set<NavigationChunkId> ids;
    std::vector<std::shared_ptr<NavigationChunk>> sourceChunks;
    sourceChunks.reserve(chunks.size());
    for (const auto& chunk : chunks) {
        if (!chunk.valid() || !ids.insert(chunk.id).second)
            return std::nullopt;
        sourceChunks.push_back(chunk.data);
    }
    NavigationChunkBuildResult prepared = NavigationChunkBuilder::prepare(sourceChunks, settings);
    if (!prepared)
        return std::nullopt;
    for (std::size_t index = 0; index < chunks.size(); ++index)
        chunks[index].data = std::move(prepared.chunks[index]);
    chunks_.insert(chunks_.end(),
                   std::make_move_iterator(chunks.begin()),
                   std::make_move_iterator(chunks.end()));
    return prepared.stats;
}

std::optional<NavigationChunkBuildStats> NavigationWorldArchive::rebuildGeneratedChunks(
    const std::vector<NavigationWorldChunkRecord>& replacements,
    const NavigationChunkBuildSettings& settings) {
    if (chunks_.empty() || replacements.empty())
        return std::nullopt;
    std::unordered_map<NavigationChunkId, std::size_t> indicesById;
    indicesById.reserve(chunks_.size());
    std::vector<std::shared_ptr<NavigationChunk>> preparedChunks;
    preparedChunks.reserve(chunks_.size());
    for (std::size_t index = 0; index < chunks_.size(); ++index) {
        if (!chunks_[index].valid() || !indicesById.emplace(chunks_[index].id, index).second)
            return std::nullopt;
        preparedChunks.push_back(chunks_[index].data);
    }

    std::unordered_set<NavigationChunkId> replacementIds;
    std::vector<NavigationChunkReplacement> changedChunks;
    changedChunks.reserve(replacements.size());
    for (const auto& replacement : replacements) {
        const auto existing = indicesById.find(replacement.id);
        if (!replacement.valid() || existing == indicesById.end()
            || !replacementIds.insert(replacement.id).second)
            return std::nullopt;
        changedChunks.push_back({existing->second, replacement.data});
    }

    NavigationChunkBuildResult prepared =
        NavigationChunkBuilder::prepareIncremental(preparedChunks, changedChunks, settings);
    if (!prepared || prepared.chunks.size() != chunks_.size())
        return std::nullopt;

    std::vector<NavigationWorldChunkRecord> next = chunks_;
    for (std::size_t index = 0; index < next.size(); ++index)
        next[index].data = std::move(prepared.chunks[index]);
    for (auto& replacement : replacements) {
        const std::size_t index = indicesById.at(replacement.id);
        next[index].estimatedBytes = replacement.estimatedBytes;
    }
    chunks_ = std::move(next);
    return prepared.stats;
}

bool NavigationWorldArchive::addDelta(NavigationWorldDelta delta) {
    if (!delta.valid()
        || std::none_of(chunks_.begin(),
                        chunks_.end(),
                        [&](const auto& current) { return current.id == delta.chunk; })
        || std::any_of(deltas_.begin(), deltas_.end(), [&](const auto& current) {
               return current.sequence == delta.sequence;
           }))
        return false;
    deltas_.push_back(std::move(delta));
    return true;
}

void NavigationWorldArchive::clear() {
    chunks_.clear();
    deltas_.clear();
}

NavigationWorldDeltaResult NavigationWorldArchive::applyDeltas() {
    NavigationWorldDeltaResult result;
    std::vector<const NavigationWorldDelta*> ordered;
    ordered.reserve(deltas_.size());
    for (const auto& delta : deltas_)
        ordered.push_back(&delta);
    std::sort(ordered.begin(), ordered.end(), [](const auto* lhs, const auto* rhs) {
        return lhs->sequence < rhs->sequence;
    });
    for (const auto* delta : ordered) {
        const auto found = std::find_if(chunks_.begin(), chunks_.end(), [&](const auto& chunk) {
            return chunk.id == delta->chunk;
        });
        if (found == chunks_.end() || !found->data)
            continue;
        const NavigationChunkUpdateResult update =
            found->data->replaceOccupied(delta->bounds, delta->occupiedCoordinates);
        ++result.deltasApplied;
        result.volumesTouched += update.volumesTouched;
        result.voxelsChanged += update.voxelsChanged;
        result.hierarchyNodesTouched += update.hierarchyNodesTouched;
    }
    return result;
}

bool NavigationWorldArchive::install(NavigationStreamingSystem& streaming) const {
    if (!streaming.valid())
        return false;
    std::vector<NavigationChunkId> installed;
    installed.reserve(chunks_.size());
    for (const auto& chunk : chunks_) {
        if (!chunk.valid())
            return false;
        const auto bounds = chunk.data->bounds();
        if (!bounds
            || !streaming.registerChunk(
                {chunk.id, *bounds, [data = chunk.data] { return data; }, chunk.estimatedBytes})) {
            for (const NavigationChunkId id : installed)
                static_cast<void>(streaming.unregisterChunk(id));
            return false;
        }
        installed.push_back(chunk.id);
    }
    return true;
}

bool NavigationWorldArchive::serialize(std::ostream& output) const {
    std::ostringstream payload(std::ios::binary | std::ios::out);
    detail::LittleEndianWriter payloadWriter(payload);
    if (!payloadWriter.count(chunks_.size()))
        return false;
    for (const auto& chunk : chunks_) {
        if (!chunk.valid())
            return false;
        std::ostringstream encoded(std::ios::binary | std::ios::out);
        if (!chunk.data->serialize(encoded))
            return false;
        const std::string bytes = encoded.str();
        if (!payloadWriter.u64(chunk.id)
            || !payloadWriter.u64(static_cast<std::uint64_t>(chunk.estimatedBytes))
            || !payloadWriter.u64(static_cast<std::uint64_t>(bytes.size()))
            || !payloadWriter.bytes(bytes))
            return false;
    }
    if (!payloadWriter.count(deltas_.size()))
        return false;
    for (const auto& delta : deltas_) {
        if (!delta.valid())
            return false;
        if (!payloadWriter.u64(delta.sequence) || !payloadWriter.u64(delta.chunk)
            || !payloadWriter.f32(delta.bounds.min.x) || !payloadWriter.f32(delta.bounds.min.y)
            || !payloadWriter.f32(delta.bounds.min.z) || !payloadWriter.f32(delta.bounds.max.x)
            || !payloadWriter.f32(delta.bounds.max.y) || !payloadWriter.f32(delta.bounds.max.z)
            || !payloadWriter.count(delta.occupiedCoordinates.size()))
            return false;
        for (const Int3 coordinate : delta.occupiedCoordinates) {
            if (!payloadWriter.i32(coordinate.x) || !payloadWriter.i32(coordinate.y)
                || !payloadWriter.i32(coordinate.z))
                return false;
        }
    }
    if (!payloadWriter.valid())
        return false;
    const std::string bytes = payload.str();
    detail::LittleEndianWriter writer(output);
    return writer.bytes(currentMagic) && writer.u32(currentVersion) && writer.u32(byteOrderMarker)
           && writer.u64(static_cast<std::uint64_t>(bytes.size())) && writer.u32(checksum(bytes))
           && writer.bytes(bytes);
}

std::optional<NavigationWorldArchive>
NavigationWorldArchive::deserialize(std::istream& input,
                                    const NavigationWorldArchiveLimits& limits) {
    if (!limits.valid())
        return std::nullopt;
    detail::LittleEndianReader reader(input);
    std::array<char, 8> magic{};
    std::uint32_t version{};
    std::uint32_t byteOrder{};
    std::uint64_t payloadSize{};
    std::uint32_t expectedChecksum{};
    if (!reader.bytes(magic))
        return std::nullopt;
    const bool currentFormat = magic == currentMagic || magic == previousProductMagic;
    const bool legacyFormat = magic == legacyMagic;
    if ((!currentFormat && !legacyFormat) || !reader.u32(version) || version != currentVersion
        || !reader.u32(byteOrder) || byteOrder != byteOrderMarker || !reader.u64(payloadSize)
        || payloadSize > limits.maximumArchiveBytes
        || payloadSize > static_cast<std::uint64_t>(std::numeric_limits<std::streamsize>::max())
        || !reader.u32(expectedChecksum))
        return std::nullopt;
    std::string bytes(static_cast<std::size_t>(payloadSize), '\0');
    if (!reader.bytes(std::span<char>(bytes.data(), bytes.size()))
        || checksum(bytes) != expectedChecksum)
        return std::nullopt;
    std::istringstream payload(bytes, std::ios::binary | std::ios::in);
    detail::LittleEndianReader payloadReader(payload);

    std::uint32_t chunkCount{};
    if (!payloadReader.u32(chunkCount) || chunkCount > limits.maximumChunks)
        return std::nullopt;
    NavigationWorldArchive result;
    for (std::uint32_t index = 0; index < chunkCount; ++index) {
        std::uint64_t id{};
        std::uint64_t estimatedBytes{};
        std::uint64_t encodedSize{};
        if (!payloadReader.u64(id) || !payloadReader.u64(estimatedBytes)
            || estimatedBytes > std::numeric_limits<std::size_t>::max()
            || !payloadReader.u64(encodedSize) || encodedSize > limits.maximumArchiveBytes
            || encodedSize
                   > static_cast<std::uint64_t>(std::numeric_limits<std::streamsize>::max()))
            return std::nullopt;
        std::string encoded(static_cast<std::size_t>(encodedSize), '\0');
        if (!payloadReader.bytes(std::span<char>(encoded.data(), encoded.size())))
            return std::nullopt;
        std::istringstream chunkInput(encoded, std::ios::binary | std::ios::in);
        auto chunk = NavigationChunk::deserialize(chunkInput, limits.chunkLimits);
        if (!chunk || chunkInput.peek() != std::char_traits<char>::eof()
            || !result.addChunk({id,
                                 static_cast<std::size_t>(estimatedBytes),
                                 std::make_shared<NavigationChunk>(std::move(*chunk))}))
            return std::nullopt;
    }

    std::uint32_t deltaCount{};
    if (!payloadReader.u32(deltaCount) || deltaCount > limits.maximumDeltas)
        return std::nullopt;
    std::size_t totalDeltaVoxels{};
    for (std::uint32_t index = 0; index < deltaCount; ++index) {
        NavigationWorldDelta delta;
        std::uint32_t coordinateCount{};
        if (!payloadReader.u64(delta.sequence) || !payloadReader.u64(delta.chunk)
            || !payloadReader.f32(delta.bounds.min.x) || !payloadReader.f32(delta.bounds.min.y)
            || !payloadReader.f32(delta.bounds.min.z) || !payloadReader.f32(delta.bounds.max.x)
            || !payloadReader.f32(delta.bounds.max.y) || !payloadReader.f32(delta.bounds.max.z)
            || !payloadReader.u32(coordinateCount)
            || coordinateCount > limits.maximumDeltaVoxels
                                     - std::min(totalDeltaVoxels, limits.maximumDeltaVoxels))
            return std::nullopt;
        totalDeltaVoxels += coordinateCount;
        delta.occupiedCoordinates.resize(coordinateCount);
        for (auto& coordinate : delta.occupiedCoordinates)
            if (!payloadReader.i32(coordinate.x) || !payloadReader.i32(coordinate.y)
                || !payloadReader.i32(coordinate.z))
                return std::nullopt;
        if (!result.addDelta(std::move(delta)))
            return std::nullopt;
    }
    if (payload.peek() != std::char_traits<char>::eof())
        return std::nullopt;
    return result;
}

} // namespace rgn
