#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace beyond_the_stars {

class ClearanceFieldCache final {
public:
    [[nodiscard]] std::optional<float> lookup(
        Int3 coordinate, float maximumDistance);
    void store(Int3 coordinate, float maximumDistance, float distance);
    void invalidate(
        Int3 minimum, Int3 maximum, float voxelSize);
    void clear();
    [[nodiscard]] ClearanceFieldStats stats() const;

private:
    static constexpr std::int32_t tileWidth = 4;
    static constexpr std::size_t sampleCountPerTile = 64;

    struct Sample {
        float distance{};
        float maximumDistance{};
        bool valid{};
    };

    struct Tile {
        std::array<Sample, sampleCountPerTile> samples{};
        float maximumInfluenceDistance{};
        std::size_t validSampleCount{};
    };

    [[nodiscard]] static Int3 tileCoordinate(Int3 coordinate) noexcept;
    [[nodiscard]] static std::size_t sampleIndex(Int3 coordinate) noexcept;
    [[nodiscard]] static bool intersectsInfluence(
        Int3 tile, float influenceDistance, Int3 minimum, Int3 maximum,
        float voxelSize) noexcept;

    mutable std::mutex mutex_;
    std::unordered_map<Int3, Tile, Int3Hash> tiles_;
    std::size_t cachedSampleCount_{};
    std::uint64_t queryCount_{};
    std::uint64_t hitCount_{};
    std::uint64_t missCount_{};
    std::uint64_t invalidationCount_{};
    std::uint64_t invalidatedTileCount_{};
};

} // namespace beyond_the_stars
