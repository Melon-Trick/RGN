#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/persistence/little_endian_io.h>
#include <beyond_the_stars/navigation/persistence/volume_archive_codec.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/navigation/volume/volume_mutation.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the private Volume::State used below.
#include <beyond_the_stars/navigation/volume/volume_state.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <limits>
#include <mutex>
#include <ostream>
#include <shared_mutex>
#include <vector>

namespace beyond_the_stars::detail {
namespace {
constexpr std::array<char, 8> currentMagic{'B', 'T', 'S', 'V', 'O', 'L', '0', '1'};
constexpr std::array<char, 8> legacyMagic{'N', 'A', 'V', '3', 'D', 'S', 'V', 'O'};
constexpr std::uint32_t currentVersion = 2;

} // namespace

bool VolumeArchiveCodec::write(const Volume& volume, std::ostream& output) {
    static_assert(sizeof(float) == sizeof(std::uint32_t));
    std::shared_lock lock(volume.mutex_);
    LittleEndianWriter writer(output);
    if (!writer.bytes(currentMagic) || !writer.u32(currentVersion) || !writer.u64(volume.id_))
        return false;
    for (const float value : {volume.volumeBounds_.min.x,
                              volume.volumeBounds_.min.y,
                              volume.volumeBounds_.min.z,
                              volume.volumeBounds_.max.x,
                              volume.volumeBounds_.max.y,
                              volume.volumeBounds_.max.z,
                              volume.voxelSize_})
        if (!writer.f32(value))
            return false;
    if (!writer.u64(static_cast<std::uint64_t>(volume.state_->occupied.size())))
        return false;
    std::vector<Int3> ordered;
    ordered.reserve(volume.state_->occupied.size());
    volume.state_->occupied.appendTo(ordered);
    std::sort(ordered.begin(), ordered.end(), [](Int3 lhs, Int3 rhs) {
        if (lhs.z != rhs.z)
            return lhs.z < rhs.z;
        if (lhs.y != rhs.y)
            return lhs.y < rhs.y;
        return lhs.x < rhs.x;
    });
    for (const Int3 coordinate : ordered) {
        if (!writer.u32(static_cast<std::uint32_t>(coordinate.x))
            || !writer.u32(static_cast<std::uint32_t>(coordinate.y))
            || !writer.u32(static_cast<std::uint32_t>(coordinate.z)))
            return false;
    }
    return writer.valid();
}

BuildResult VolumeArchiveCodec::read(std::istream& input, const VolumeArchiveLimits& limits) {
    if (limits.maximumVoxelCount == 0 || limits.maximumOccupiedVoxelCount == 0)
        return {{}, BuildError::invalidData, "serialization limits must be non-zero"};

    LittleEndianReader reader(input);
    std::array<char, 8> magic{};
    if (!reader.bytes(magic))
        return {{}, BuildError::invalidData, "invalid BeyondTheStars volume archive header"};
    std::uint32_t version{};
    const bool currentFormat = magic == currentMagic;
    const bool legacyFormat = magic == legacyMagic;
    if ((!currentFormat && !legacyFormat) || !reader.u32(version)
        || (currentFormat && version != currentVersion)
        || (legacyFormat && version != 1 && version != currentVersion))
        return {{}, BuildError::invalidData, "invalid BeyondTheStars volume archive header"};

    VolumeId persistedId{};
    if (version == currentVersion
        && (!reader.u64(persistedId) || persistedId == 0
            || persistedId == std::numeric_limits<VolumeId>::max()))
        return {{}, BuildError::invalidData, "invalid persisted volume ID"};

    std::array<float, 7> values{};
    for (float& value : values)
        if (!reader.f32(value))
            return {{}, BuildError::ioFailure, "truncated BeyondTheStars volume archive header"};
    const Aabb bounds{{values[0], values[1], values[2]}, {values[3], values[4], values[5]}};
    BuildResult result = Volume::create(bounds, {values[6], 0.0F, limits.maximumVoxelCount});
    if (!result)
        return result;
    if (version == currentVersion) {
        result.volume->id_ = persistedId;
        Volume::reserveId(persistedId);
    }

    std::uint64_t count{};
    if (!reader.u64(count))
        return {{}, BuildError::ioFailure, "missing occupied voxel count"};
    const auto stats = result.volume->stats();
    if (count > limits.maximumOccupiedVoxelCount || count > stats.voxelCount)
        return {{}, BuildError::invalidData, "occupied voxel count exceeds configured limits"};

    std::unique_lock lock(result.volume->mutex_);
    result.volume->state_->occupied.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t index = 0; index < count; ++index) {
        std::uint32_t x{}, y{}, z{};
        if (!reader.u32(x) || !reader.u32(y) || !reader.u32(z))
            return {{}, BuildError::ioFailure, "truncated occupied voxel data"};
        if (x > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max())
            || y > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max())
            || z > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
            return {{}, BuildError::invalidData, "voxel coordinate overflow"};
        const Int3 coordinate{static_cast<std::int32_t>(x),
                              static_cast<std::int32_t>(y),
                              static_cast<std::int32_t>(z)};
        if (!result.volume->contains(coordinate)
            || !result.volume->state_->occupied.insert(coordinate))
            return {{}, BuildError::invalidData, "invalid or duplicate occupied voxel"};
    }
    VolumeMutation::rebuildDerived(*result.volume->state_, result.volume->dimensions_);
    return result;
}

} // namespace beyond_the_stars::detail
