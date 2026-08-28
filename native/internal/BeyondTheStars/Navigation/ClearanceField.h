#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {

namespace distance_backend {
class DistancePropagation;
}

class ClearanceFieldCache final {
public:
    ClearanceFieldCache(Int3 dimensions, float voxelSize,
                        std::uint64_t maximumPropagatedVoxelCount,
                        float maximumPropagatedDistance);
    ClearanceFieldCache(const ClearanceFieldCache& other);
    ClearanceFieldCache& operator=(const ClearanceFieldCache&) = delete;
    ~ClearanceFieldCache();
    [[nodiscard]] std::optional<float> lookup(
        Int3 coordinate, float maximumDistance);
    [[nodiscard]] std::optional<float> propagatedDistance(
        Int3 coordinate, float maximumDistance) const;
    void store(Int3 coordinate, float maximumDistance, float distance);
    void invalidate(
        Int3 minimum, Int3 maximum, float voxelSize);
    void clear();
    void updateOccupancy(const std::vector<std::pair<Int3, bool>>& changes);
    void rebuild(const std::unordered_set<Int3, Int3Hash>& occupied);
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
    Int3 dimensions_{};
    float voxelSize_{};
    float maximumPropagatedDistance_{};
    std::unordered_map<Int3, Tile, Int3Hash> tiles_;
    std::unique_ptr<distance_backend::DistancePropagation> propagation_;
    std::size_t cachedSampleCount_{};
    std::uint64_t queryCount_{};
    std::uint64_t hitCount_{};
    std::uint64_t missCount_{};
    std::uint64_t invalidationCount_{};
    std::uint64_t invalidatedTileCount_{};
    std::uint64_t propagationUpdateCount_{};
    std::uint64_t propagationWorkItemCount_{};
};

} // namespace beyond_the_stars
