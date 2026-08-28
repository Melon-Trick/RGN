#include <BeyondTheStars/Navigation/Persistence/VolumeArchiveCodec.h>

#include <BeyondTheStars/Navigation/VolumeStorage.h>

#include <algorithm>
#include <array>
#include <bit>
#include <istream>
#include <limits>
#include <mutex>
#include <ostream>

namespace beyond_the_stars::detail {
namespace {
constexpr std::array<char, 8> currentMagic{
    'B', 'T', 'S', 'V', 'O', 'L', '0', '1'};
constexpr std::array<char, 8> legacyMagic{
    'N', 'A', 'V', '3', 'D', 'S', 'V', 'O'};
constexpr std::uint32_t currentVersion = 2;

void writeU32(std::ostream& output, std::uint32_t value) {
    const std::array<char, 4> bytes{
        static_cast<char>(value), static_cast<char>(value >> 8U),
        static_cast<char>(value >> 16U), static_cast<char>(value >> 24U)};
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

void writeU64(std::ostream& output, std::uint64_t value) {
    for (unsigned shift = 0; shift < 64; shift += 8)
        output.put(static_cast<char>(value >> shift));
}

void writeFloat(std::ostream& output, float value) {
    writeU32(output, std::bit_cast<std::uint32_t>(value));
}

bool readU32(std::istream& input, std::uint32_t& value) {
    std::array<unsigned char, 4> bytes{};
    input.read(reinterpret_cast<char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    if (!input) return false;
    value = static_cast<std::uint32_t>(bytes[0]) |
            static_cast<std::uint32_t>(bytes[1]) << 8U |
            static_cast<std::uint32_t>(bytes[2]) << 16U |
            static_cast<std::uint32_t>(bytes[3]) << 24U;
    return true;
}

bool readU64(std::istream& input, std::uint64_t& value) {
    value = 0;
    for (unsigned shift = 0; shift < 64; shift += 8) {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(byte))
                 << shift;
    }
    return true;
}

bool readFloat(std::istream& input, float& value) {
    std::uint32_t bits{};
    if (!readU32(input, bits)) return false;
    value = std::bit_cast<float>(bits);
    return true;
}
} // namespace

bool VolumeArchiveCodec::write(const Volume& volume, std::ostream& output) {
    static_assert(sizeof(float) == sizeof(std::uint32_t));
    std::shared_lock lock(volume.mutex_);
    output.write(currentMagic.data(),
                 static_cast<std::streamsize>(currentMagic.size()));
    writeU32(output, currentVersion);
    writeU64(output, volume.id_);
    for (const float value : {
             volume.volumeBounds_.min.x, volume.volumeBounds_.min.y,
             volume.volumeBounds_.min.z, volume.volumeBounds_.max.x,
             volume.volumeBounds_.max.y, volume.volumeBounds_.max.z,
             volume.voxelSize_})
        writeFloat(output, value);
    writeU64(output,
             static_cast<std::uint64_t>(volume.storage_->occupied.size()));
    std::vector<Int3> ordered;
    ordered.reserve(volume.storage_->occupied.size());
    volume.storage_->occupied.appendTo(ordered);
    std::sort(ordered.begin(), ordered.end(), [](Int3 lhs, Int3 rhs) {
        if (lhs.z != rhs.z) return lhs.z < rhs.z;
        if (lhs.y != rhs.y) return lhs.y < rhs.y;
        return lhs.x < rhs.x;
    });
    for (const Int3 coordinate : ordered) {
        writeU32(output, static_cast<std::uint32_t>(coordinate.x));
        writeU32(output, static_cast<std::uint32_t>(coordinate.y));
        writeU32(output, static_cast<std::uint32_t>(coordinate.z));
    }
    return static_cast<bool>(output);
}

BuildResult VolumeArchiveCodec::read(
    std::istream& input, const SerializationLimits& limits) {
    if (limits.maximumVoxelCount == 0 ||
        limits.maximumOccupiedVoxelCount == 0)
        return {{}, BuildError::invalidData,
                "serialization limits must be non-zero"};

    std::array<char, 8> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    std::uint32_t version{};
    const bool currentFormat = magic == currentMagic;
    const bool legacyFormat = magic == legacyMagic;
    if (!input || (!currentFormat && !legacyFormat) ||
        !readU32(input, version) ||
        (currentFormat && version != currentVersion) ||
        (legacyFormat && version != 1 && version != currentVersion))
        return {{}, BuildError::invalidData,
                "invalid BeyondTheStars volume archive header"};

    VolumeId persistedId{};
    if (version == currentVersion &&
        (!readU64(input, persistedId) || persistedId == 0 ||
         persistedId == std::numeric_limits<VolumeId>::max()))
        return {{}, BuildError::invalidData,
                "invalid persisted volume ID"};

    std::array<float, 7> values{};
    for (float& value : values)
        if (!readFloat(input, value))
            return {{}, BuildError::ioFailure,
                    "truncated BeyondTheStars volume archive header"};
    const Aabb bounds{{values[0], values[1], values[2]},
                      {values[3], values[4], values[5]}};
    BuildResult result = Volume::create(
        bounds, {values[6], 0.0F, limits.maximumVoxelCount});
    if (!result) return result;
    if (version == currentVersion) {
        result.volume->id_ = persistedId;
        Volume::reserveId(persistedId);
    }

    std::uint64_t count{};
    if (!readU64(input, count))
        return {{}, BuildError::ioFailure,
                "missing occupied voxel count"};
    const auto stats = result.volume->stats();
    if (count > limits.maximumOccupiedVoxelCount || count > stats.voxelCount)
        return {{}, BuildError::invalidData,
                "occupied voxel count exceeds configured limits"};

    std::unique_lock lock(result.volume->mutex_);
    result.volume->storage_->occupied.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t index = 0; index < count; ++index) {
        std::uint32_t x{}, y{}, z{};
        if (!readU32(input, x) || !readU32(input, y) || !readU32(input, z))
            return {{}, BuildError::ioFailure,
                    "truncated occupied voxel data"};
        if (x > static_cast<std::uint32_t>(
                    std::numeric_limits<std::int32_t>::max()) ||
            y > static_cast<std::uint32_t>(
                    std::numeric_limits<std::int32_t>::max()) ||
            z > static_cast<std::uint32_t>(
                    std::numeric_limits<std::int32_t>::max()))
            return {{}, BuildError::invalidData,
                    "voxel coordinate overflow"};
        const Int3 coordinate{
            static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
            static_cast<std::int32_t>(z)};
        if (!result.volume->contains(coordinate) ||
            !result.volume->storage_->occupied.insert(coordinate))
            return {{}, BuildError::invalidData,
                    "invalid or duplicate occupied voxel"};
    }
    result.volume->rebuildHierarchyLocked();
    result.volume->rebuildClearanceFieldLocked();
    return result;
}

} // namespace beyond_the_stars::detail
