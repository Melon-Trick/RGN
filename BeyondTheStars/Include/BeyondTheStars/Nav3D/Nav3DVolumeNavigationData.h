#pragma once

#include <BeyondTheStars/Nav3D/Nav3DDataGenerator.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct Nav3DVolumeNavigationDataSettings {
    BuildSettings generation{};
    std::string debugLabel;
    std::int32_t debugVolumeIndex{-1};
};

class Nav3DVolumeNavigationData;
struct PartitionedGenerationResult;

class Nav3DVolumeNavigationData final {
public:
    Nav3DVolumeNavigationData() = default;
    explicit Nav3DVolumeNavigationData(
        std::shared_ptr<Volume> volume,
        Nav3DVolumeNavigationDataSettings settings = {});

    [[nodiscard]] static std::optional<Nav3DVolumeNavigationData> generate(
        Aabb bounds, const GeometryProvider& geometry,
        Nav3DVolumeNavigationDataSettings settings = {});
    [[nodiscard]] static PartitionedGenerationResult generatePartitions(
        Aabb bounds, const GeometryProvider& geometry, const Nav3DSettings& settings = {});

    [[nodiscard]] bool valid() const noexcept { return volume_ != nullptr; }
    [[nodiscard]] explicit operator bool() const noexcept { return valid(); }
    [[nodiscard]] VolumeId volumeId() const noexcept { return volume_ ? volume_->id() : 0; }
    [[nodiscard]] const std::shared_ptr<Volume>& volume() const noexcept { return volume_; }
    [[nodiscard]] const Aabb* volumeBounds() const noexcept;
    [[nodiscard]] const Aabb* navigationBounds() const noexcept;
    [[nodiscard]] Int3 voxelDimensions() const noexcept;
    [[nodiscard]] const Nav3DVolumeNavigationDataSettings& settings() const noexcept {
        return settings_;
    }
    void setSettings(Nav3DVolumeNavigationDataSettings settings) {
        settings_ = std::move(settings);
    }

    [[nodiscard]] std::optional<Int3> voxelFromPosition(Vec3 position) const noexcept;
    [[nodiscard]] Vec3 leafNodePosition(MortonCode morton) const noexcept;
    [[nodiscard]] Vec3 nodePosition(std::uint8_t layer, MortonCode morton) const noexcept;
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
    Nav3DVolumeNavigationDataSettings settings_{};
    bool inNavigationDataChunk_{};
};

struct PartitionedGenerationResult {
    std::vector<Nav3DVolumeNavigationData> volumes;
    BuildError error{BuildError::none};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return error == BuildError::none && !volumes.empty();
    }
};

} // namespace beyond_the_stars
