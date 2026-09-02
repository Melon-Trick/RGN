#pragma once

#include <beyond_the_stars/navigation/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars::clearance_detail {
class DistancePropagation;
}

namespace beyond_the_stars::detail {

class VolumeClearanceField final {
public:
    VolumeClearanceField(Aabb volumeBounds,
                         Aabb navigationBounds,
                         Int3 dimensions,
                         float voxelSize,
                         std::uint64_t maximumPropagatedVoxelCount,
                         float maximumPropagatedDistance);
    VolumeClearanceField(const VolumeClearanceField& other);
    VolumeClearanceField& operator=(const VolumeClearanceField&) = delete;
    VolumeClearanceField(VolumeClearanceField&&) = delete;
    VolumeClearanceField& operator=(VolumeClearanceField&&) = delete;
    ~VolumeClearanceField();

    [[nodiscard]] float
    clearance(Int3 coordinate, float maximumDistance, const VolumeOccupancyView& occupancy);
    [[nodiscard]] float clearanceAt(Vec3 position,
                                    Int3 coordinate,
                                    float maximumDistance,
                                    const VolumeOccupancyView& occupancy) const;
    [[nodiscard]] Vec3
    gradient(Int3 coordinate, float maximumDistance, const VolumeOccupancyView& occupancy);

    void invalidate(Int3 minimum, Int3 maximum);
    void clear();
    void updateOccupancy(const std::vector<std::pair<Int3, bool>>& changes);
    void rebuild(const VolumeOccupancyView& occupancy);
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
        Int3 tile, float influenceDistance, Int3 minimum, Int3 maximum, float voxelSize) noexcept;
    [[nodiscard]] std::optional<float> lookup(Int3 coordinate, float maximumDistance);
    [[nodiscard]] std::optional<float> propagatedDistance(Int3 coordinate,
                                                          float maximumDistance) const;
    void store(Int3 coordinate, float maximumDistance, float distance);

    mutable std::mutex mutex_;
    Aabb volumeBounds_{};
    Vec3 navigationOrigin_{};
    Int3 dimensions_{};
    float voxelSize_{};
    float maximumPropagatedDistance_{};
    std::unordered_map<Int3, Tile, Int3Hash> tiles_;
    std::unique_ptr<clearance_detail::DistancePropagation> propagation_;
    std::size_t cachedSampleCount_{};
    std::uint64_t queryCount_{};
    std::uint64_t hitCount_{};
    std::uint64_t missCount_{};
    std::uint64_t invalidationCount_{};
    std::uint64_t invalidatedTileCount_{};
    std::uint64_t propagationUpdateCount_{};
    std::uint64_t propagationWorkItemCount_{};
};

} // namespace beyond_the_stars::detail
