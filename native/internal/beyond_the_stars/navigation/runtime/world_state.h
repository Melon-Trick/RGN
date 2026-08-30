#pragma once

#include <beyond_the_stars/navigation/runtime/navigation_snapshot.h>
#include <beyond_the_stars/navigation/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars::detail {

class WorldSpatialIndex final {
public:
    explicit WorldSpatialIndex(std::span<const NavigationSnapshotVolume> volumes);

    [[nodiscard]] std::optional<std::size_t>
    finestContaining(Vec3 position,
                     std::span<const NavigationSnapshotVolume> volumes) const noexcept;

private:
    struct Node {
        Aabb bounds{};
        std::uint32_t first{};
        std::uint32_t second{};
        std::size_t volumeIndex{};
        bool leaf{};
    };

    [[nodiscard]] std::uint32_t build(std::vector<std::size_t>& indices,
                                      std::size_t begin,
                                      std::size_t end,
                                      std::span<const NavigationSnapshotVolume> volumes);

    std::vector<Node> nodes_;
};

class WorldConnectivityIndex final {
public:
    WorldConnectivityIndex(std::uint64_t worldGeneration,
                           std::span<const NavigationSnapshotVolume> volumes);
    WorldConnectivityIndex(std::uint64_t worldGeneration,
                           std::span<const NavigationSnapshotVolume> volumes,
                           std::span<const NavigationPortal> portals);

    [[nodiscard]] NavigationRoute route(NavigationTopologyNodeId start,
                                        NavigationTopologyNodeId goal) const;
    [[nodiscard]] std::vector<NavigationPortal> portals() const;
    [[nodiscard]] bool valid() const noexcept {
        return valid_;
    }

private:
    std::uint64_t worldGeneration_{};
    NavigationConnectivityGraph graph_;
    bool valid_{};
};

template <class VolumePointer>
class WorldState final {
public:
    WorldState(std::uint64_t generation, std::vector<VolumePointer> volumes)
        : generation_(generation), volumes_(std::move(volumes)), metadata_(makeMetadata(volumes_)),
          spatial_(metadata_), connectivity_(generation_, metadata_) {
        buildIds();
    }
    WorldState(std::uint64_t generation,
               std::vector<VolumePointer> volumes,
               std::vector<NavigationPortal> portals)
        : generation_(generation), volumes_(std::move(volumes)), metadata_(makeMetadata(volumes_)),
          spatial_(metadata_), connectivity_(generation_, metadata_, portals),
          explicitTopology_(true) {
        buildIds();
    }

    [[nodiscard]] bool valid() const noexcept {
        return ids_.size() == volumes_.size() && connectivity_.valid();
    }
    [[nodiscard]] bool explicitTopology() const noexcept {
        return explicitTopology_;
    }
    [[nodiscard]] std::vector<NavigationPortal> portals() const {
        return connectivity_.portals();
    }
    [[nodiscard]] std::uint64_t generation() const noexcept {
        return generation_;
    }
    [[nodiscard]] const std::vector<VolumePointer>& volumes() const noexcept {
        return volumes_;
    }
    [[nodiscard]] const std::vector<NavigationSnapshotVolume>& metadata() const noexcept {
        return metadata_;
    }
    [[nodiscard]] const std::vector<VolumeId>& volumeIds() const noexcept {
        return sortedIds_;
    }
    [[nodiscard]] VolumePointer volume(VolumeId id) const {
        const auto found = ids_.find(id);
        return found == ids_.end() ? VolumePointer{} : volumes_[found->second];
    }
    [[nodiscard]] const NavigationSnapshotVolume* metadata(VolumeId id) const {
        const auto found = ids_.find(id);
        return found == ids_.end() ? nullptr : &metadata_[found->second];
    }
    [[nodiscard]] VolumePointer volumeAt(Vec3 position) const {
        const auto index = spatial_.finestContaining(position, metadata_);
        return index ? volumes_[*index] : VolumePointer{};
    }
    [[nodiscard]] NavigationRoute route(Vec3 start, Vec3 goal) const {
        const auto startIndex = spatial_.finestContaining(start, metadata_);
        const auto goalIndex = spatial_.finestContaining(goal, metadata_);
        if (!startIndex || !goalIndex)
            return {};
        return connectivity_.route(metadata_[*startIndex].id, metadata_[*goalIndex].id);
    }

private:
    void buildIds() {
        ids_.reserve(volumes_.size());
        sortedIds_.reserve(volumes_.size());
        for (std::size_t index = 0; index < volumes_.size(); ++index) {
            ids_.emplace(volumes_[index]->id(), index);
            sortedIds_.push_back(volumes_[index]->id());
        }
        std::sort(sortedIds_.begin(), sortedIds_.end());
    }
    [[nodiscard]] static std::vector<NavigationSnapshotVolume>
    makeMetadata(const std::vector<VolumePointer>& volumes) {
        std::vector<NavigationSnapshotVolume> result;
        result.reserve(volumes.size());
        for (const auto& volume : volumes)
            result.push_back(
                {volume->id(), volume->revision(), volume->volumeBounds(), volume->voxelSize()});
        return result;
    }

    std::uint64_t generation_{};
    std::vector<VolumePointer> volumes_;
    std::vector<NavigationSnapshotVolume> metadata_;
    std::unordered_map<VolumeId, std::size_t> ids_;
    std::vector<VolumeId> sortedIds_;
    WorldSpatialIndex spatial_;
    WorldConnectivityIndex connectivity_;
    bool explicitTopology_{};
};

using MutableWorldState = WorldState<std::shared_ptr<Volume>>;
using ImmutableWorldState = WorldState<std::shared_ptr<const Volume>>;

} // namespace beyond_the_stars::detail
