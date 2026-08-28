#include <BeyondTheStars/Navigation/Runtime/NavigationWorldArchive.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <istream>
#include <limits>
#include <ostream>
#include <sstream>
#include <string>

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

void writeI32(std::ostream& output, std::int32_t value) {
    writeU32(output, std::bit_cast<std::uint32_t>(value));
}

void writeFloat(std::ostream& output, float value) {
    writeU32(output, std::bit_cast<std::uint32_t>(value));
}

bool readU32(std::istream& input, std::uint32_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint32_t>(
                     static_cast<unsigned char>(byte)) << shift;
    }
    return true;
}

bool readU64(std::istream& input, std::uint64_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 64; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint64_t>(
                     static_cast<unsigned char>(byte)) << shift;
    }
    return true;
}

bool readI32(std::istream& input, std::int32_t& value) {
    std::uint32_t bits{};
    if (!readU32(input, bits)) return false;
    value = std::bit_cast<std::int32_t>(bits);
    return true;
}

bool readFloat(std::istream& input, float& value) {
    std::uint32_t bits{};
    if (!readU32(input, bits)) return false;
    value = std::bit_cast<float>(bits);
    return std::isfinite(value);
}

std::uint32_t checksum(std::string_view bytes) noexcept {
    std::uint32_t result = 0xFFFFFFFFU;
    for (const unsigned char byte : bytes) {
        result ^= byte;
        for (int bit = 0; bit < 8; ++bit)
            result = (result >> 1U) ^
                     (0xEDB88320U & (0U - (result & 1U)));
    }
    return ~result;
}

bool writeCount(std::ostream& output, std::size_t count) {
    if (count > std::numeric_limits<std::uint32_t>::max()) return false;
    writeU32(output, static_cast<std::uint32_t>(count));
    return true;
}

} // namespace

bool NavigationWorldChunkRecord::valid() const noexcept {
    return id != 0 && estimatedBytes > 0 && data && data->bounds().has_value();
}

bool NavigationWorldDelta::valid() const noexcept {
    if (sequence == 0 || chunk == 0 || !bounds.valid()) return false;
    for (const Int3 coordinate : occupiedCoordinates)
        if (coordinate.x < 0 || coordinate.y < 0 || coordinate.z < 0)
            return false;
    return true;
}

bool NavigationWorldArchiveLimits::valid() const noexcept {
    return maximumArchiveBytes > 0 && maximumChunks > 0 &&
           maximumDeltas > 0 && maximumDeltaVoxels > 0 &&
           chunkLimits.maximumVolumes > 0;
}

bool NavigationWorldArchive::addChunk(NavigationWorldChunkRecord chunk) {
    if (!chunk.valid() || std::any_of(
            chunks_.begin(), chunks_.end(),
            [&](const auto& current) { return current.id == chunk.id; }))
        return false;
    chunks_.push_back(std::move(chunk));
    return true;
}

bool NavigationWorldArchive::addDelta(NavigationWorldDelta delta) {
    if (!delta.valid() || std::none_of(
            chunks_.begin(), chunks_.end(),
            [&](const auto& current) { return current.id == delta.chunk; }) ||
        std::any_of(deltas_.begin(), deltas_.end(), [&](const auto& current) {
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
    for (const auto& delta : deltas_) ordered.push_back(&delta);
    std::sort(ordered.begin(), ordered.end(), [](const auto* lhs, const auto* rhs) {
        return lhs->sequence < rhs->sequence;
    });
    for (const auto* delta : ordered) {
        const auto found = std::find_if(
            chunks_.begin(), chunks_.end(), [&](const auto& chunk) {
                return chunk.id == delta->chunk;
            });
        if (found == chunks_.end() || !found->data) continue;
        const NavigationChunkUpdateResult update = found->data->replaceOccupied(
            delta->bounds, delta->occupiedCoordinates);
        ++result.deltasApplied;
        result.volumesTouched += update.volumesTouched;
        result.voxelsChanged += update.voxelsChanged;
        result.hierarchyNodesTouched += update.hierarchyNodesTouched;
    }
    return result;
}

bool NavigationWorldArchive::install(
    NavigationStreamingSystem& streaming) const {
    if (!streaming.valid()) return false;
    std::vector<NavigationChunkId> installed;
    installed.reserve(chunks_.size());
    for (const auto& chunk : chunks_) {
        if (!chunk.valid()) return false;
        const auto bounds = chunk.data->bounds();
        if (!bounds || !streaming.registerChunk(
                {chunk.id, *bounds,
                 [data = chunk.data] { return data; }, chunk.estimatedBytes})) {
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
    if (!writeCount(payload, chunks_.size())) return false;
    for (const auto& chunk : chunks_) {
        if (!chunk.valid()) return false;
        std::ostringstream encoded(std::ios::binary | std::ios::out);
        if (!chunk.data->serialize(encoded)) return false;
        const std::string bytes = encoded.str();
        writeU64(payload, chunk.id);
        writeU64(payload, static_cast<std::uint64_t>(chunk.estimatedBytes));
        writeU64(payload, static_cast<std::uint64_t>(bytes.size()));
        payload.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    if (!writeCount(payload, deltas_.size())) return false;
    for (const auto& delta : deltas_) {
        if (!delta.valid()) return false;
        writeU64(payload, delta.sequence);
        writeU64(payload, delta.chunk);
        writeFloat(payload, delta.bounds.min.x);
        writeFloat(payload, delta.bounds.min.y);
        writeFloat(payload, delta.bounds.min.z);
        writeFloat(payload, delta.bounds.max.x);
        writeFloat(payload, delta.bounds.max.y);
        writeFloat(payload, delta.bounds.max.z);
        if (!writeCount(payload, delta.occupiedCoordinates.size())) return false;
        for (const Int3 coordinate : delta.occupiedCoordinates) {
            writeI32(payload, coordinate.x);
            writeI32(payload, coordinate.y);
            writeI32(payload, coordinate.z);
        }
    }
    if (!payload) return false;
    const std::string bytes = payload.str();
    constexpr std::array<char, 8> magic{'B','T','S','N','A','V','W','1'};
    output.write(magic.data(), static_cast<std::streamsize>(magic.size()));
    writeU32(output, 1);
    writeU32(output, 0x01020304U);
    writeU64(output, static_cast<std::uint64_t>(bytes.size()));
    writeU32(output, checksum(bytes));
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(output);
}

std::optional<NavigationWorldArchive> NavigationWorldArchive::deserialize(
    std::istream& input, const NavigationWorldArchiveLimits& limits) {
    if (!limits.valid()) return std::nullopt;
    constexpr std::array<char, 8> expected{'B','T','S','N','A','V','W','1'};
    std::array<char, 8> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    std::uint32_t version{};
    std::uint32_t byteOrder{};
    std::uint64_t payloadSize{};
    std::uint32_t expectedChecksum{};
    if (!input || magic != expected || !readU32(input, version) || version != 1 ||
        !readU32(input, byteOrder) || byteOrder != 0x01020304U ||
        !readU64(input, payloadSize) ||
        payloadSize > limits.maximumArchiveBytes ||
        payloadSize > static_cast<std::uint64_t>(
            std::numeric_limits<std::streamsize>::max()) ||
        !readU32(input, expectedChecksum))
        return std::nullopt;
    std::string bytes(static_cast<std::size_t>(payloadSize), '\0');
    input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!input || checksum(bytes) != expectedChecksum) return std::nullopt;
    std::istringstream payload(bytes, std::ios::binary | std::ios::in);

    std::uint32_t chunkCount{};
    if (!readU32(payload, chunkCount) || chunkCount > limits.maximumChunks)
        return std::nullopt;
    NavigationWorldArchive result;
    for (std::uint32_t index = 0; index < chunkCount; ++index) {
        std::uint64_t id{};
        std::uint64_t estimatedBytes{};
        std::uint64_t encodedSize{};
        if (!readU64(payload, id) || !readU64(payload, estimatedBytes) ||
            estimatedBytes > std::numeric_limits<std::size_t>::max() ||
            !readU64(payload, encodedSize) ||
            encodedSize > limits.maximumArchiveBytes ||
            encodedSize > static_cast<std::uint64_t>(
                std::numeric_limits<std::streamsize>::max()))
            return std::nullopt;
        std::string encoded(static_cast<std::size_t>(encodedSize), '\0');
        payload.read(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (!payload) return std::nullopt;
        std::istringstream chunkInput(encoded, std::ios::binary | std::ios::in);
        auto chunk = NavigationDataChunk::deserialize(
            chunkInput, limits.chunkLimits);
        if (!chunk || chunkInput.peek() != std::char_traits<char>::eof() ||
            !result.addChunk(
                {id, static_cast<std::size_t>(estimatedBytes),
                 std::make_shared<NavigationDataChunk>(std::move(*chunk))}))
            return std::nullopt;
    }

    std::uint32_t deltaCount{};
    if (!readU32(payload, deltaCount) || deltaCount > limits.maximumDeltas)
        return std::nullopt;
    std::size_t totalDeltaVoxels{};
    for (std::uint32_t index = 0; index < deltaCount; ++index) {
        NavigationWorldDelta delta;
        std::uint32_t coordinateCount{};
        if (!readU64(payload, delta.sequence) || !readU64(payload, delta.chunk) ||
            !readFloat(payload, delta.bounds.min.x) ||
            !readFloat(payload, delta.bounds.min.y) ||
            !readFloat(payload, delta.bounds.min.z) ||
            !readFloat(payload, delta.bounds.max.x) ||
            !readFloat(payload, delta.bounds.max.y) ||
            !readFloat(payload, delta.bounds.max.z) ||
            !readU32(payload, coordinateCount) ||
            coordinateCount > limits.maximumDeltaVoxels -
                                  std::min(totalDeltaVoxels,
                                           limits.maximumDeltaVoxels))
            return std::nullopt;
        totalDeltaVoxels += coordinateCount;
        delta.occupiedCoordinates.resize(coordinateCount);
        for (auto& coordinate : delta.occupiedCoordinates)
            if (!readI32(payload, coordinate.x) ||
                !readI32(payload, coordinate.y) ||
                !readI32(payload, coordinate.z))
                return std::nullopt;
        if (!result.addDelta(std::move(delta))) return std::nullopt;
    }
    if (payload.peek() != std::char_traits<char>::eof()) return std::nullopt;
    return result;
}

} // namespace beyond_the_stars
