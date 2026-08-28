#pragma once

#include <BeyondTheStars/Navigation/NavigationDataGenerator.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct NavigationVolumeNavigationDataSettings {
    BuildSettings generation{};
    std::string debugLabel;
    std::int32_t debugVolumeIndex{-1};
};

class NavigationVolumeNavigationData;
struct PartitionedGenerationResult;

class NavigationVolumeNavigationData final {
public:
    NavigationVolumeNavigationData() = default;
    explicit NavigationVolumeNavigationData(
        std::shared_ptr<Volume> volume,
        NavigationVolumeNavigationDataSettings settings = {});

    [[nodiscard]] static std::optional<NavigationVolumeNavigationData> generate(
        Aabb bounds, const GeometryProvider& geometry,
        NavigationVolumeNavigationDataSettings settings = {});
    [[nodiscard]] static PartitionedGenerationResult generatePartitions(
        Aabb bounds, const GeometryProvider& geometry, const NavigationSettings& settings = {});

    [[nodiscard]] bool valid() const noexcept { return volume_ != nullptr; }
    [[nodiscard]] explicit operator bool() const noexcept { return valid(); }
    [[nodiscard]] VolumeId volumeId() const noexcept { return volume_ ? volume_->id() : 0; }
    [[nodiscard]] const std::shared_ptr<Volume>& volume() const noexcept { return volume_; }
    [[nodiscard]] const Aabb* volumeBounds() const noexcept;
    [[nodiscard]] const Aabb* navigationBounds() const noexcept;
    [[nodiscard]] Int3 voxelDimensions() const noexcept;
    [[nodiscard]] const NavigationVolumeNavigationDataSettings& settings() const noexcept {
        return settings_;
    }
    void setSettings(NavigationVolumeNavigationDataSettings settings) {
        settings_ = std::move(settings);
    }

    [[nodiscard]] std::optional<Int3> voxelFromPosition(Vec3 position) const noexcept;
    [[nodiscard]] Vec3 leafNodePosition(SpatialCode spatialCode) const noexcept;
    [[nodiscard]] Vec3 nodePosition(std::uint8_t layer, SpatialCode spatialCode) const noexcept;
    [[nodiscard]] std::optional<Int3> findNearestNavigableNode(
        Vec3 position, float agentRadius = 0.0F,
        std::size_t maximumVisited = 100'000) const;
    [[nodiscard]] std::vector<Int3> nodeNeighbours(
        Int3 coordinate, int connectivity = 26, float agentRadius = 0.0F) const;
    [[nodiscard]] float layerRatio(std::uint8_t layer) const noexcept;
    [[nodiscard]] float layerInverseRatio(std::uint8_t layer) const noexcept;
    [[nodiscard]] float layerNodeSize(std::uint8_t layer) const noexcept;
    [[nodiscard]] float layerNodeExtent(std::uint8_t layer) const noexcept;

    void setInNavigationDataChunk(bool value) noexcept { inNavigationDataChunk_ = value; }
    [[nodiscard]] bool inNavigationDataChunk() const noexcept {
        return inNavigationDataChunk_;
    }
    void reset() noexcept;

private:
    std::shared_ptr<Volume> volume_;
    NavigationVolumeNavigationDataSettings settings_{};
    bool inNavigationDataChunk_{};
};

struct PartitionedGenerationResult {
    std::vector<NavigationVolumeNavigationData> volumes;
    BuildError error{BuildError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return error == BuildError::none && !volumes.empty();
    }
};

} // namespace beyond_the_stars
