#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/runtime/navigation_snapshot.h>
#include <beyond_the_stars/navigation/runtime/world_state.h>
#include <beyond_the_stars/navigation/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars::detail {
namespace {
Aabb combine(Aabb first, Aabb second) noexcept {
    return {{std::min(first.min.x, second.min.x),
             std::min(first.min.y, second.min.y),
             std::min(first.min.z, second.min.z)},
            {std::max(first.max.x, second.max.x),
             std::max(first.max.y, second.max.y),
             std::max(first.max.z, second.max.z)}};
}
} // namespace

WorldSpatialIndex::WorldSpatialIndex(std::span<const NavigationSnapshotVolume> volumes) {
    if (volumes.empty())
        return;
    std::vector<std::size_t> indices(volumes.size());
    for (std::size_t index = 0; index < indices.size(); ++index)
        indices[index] = index;
    nodes_.reserve(volumes.size() * 2 - 1);
    static_cast<void>(build(indices, 0, indices.size(), volumes));
}

std::uint32_t WorldSpatialIndex::build(std::vector<std::size_t>& indices,
                                       std::size_t begin,
                                       std::size_t end,
                                       std::span<const NavigationSnapshotVolume> volumes) {
    const auto nodeIndex = static_cast<std::uint32_t>(nodes_.size());
    nodes_.push_back({});
    if (end - begin == 1) {
        nodes_[nodeIndex] = {volumes[indices[begin]].bounds, 0, 0, indices[begin], true};
        return nodeIndex;
    }

    Aabb bounds = volumes[indices[begin]].bounds;
    for (std::size_t index = begin + 1; index < end; ++index)
        bounds = combine(bounds, volumes[indices[index]].bounds);
    const Vec3 size = bounds.size();
    const int axis = size.y > size.x && size.y >= size.z  ? 1
                     : size.z > size.x && size.z > size.y ? 2
                                                          : 0;
    const auto coordinate = [axis](Vec3 value) {
        return axis == 0 ? value.x : axis == 1 ? value.y : value.z;
    };
    const std::size_t middle = begin + (end - begin) / 2;
    std::nth_element(indices.begin() + static_cast<std::ptrdiff_t>(begin),
                     indices.begin() + static_cast<std::ptrdiff_t>(middle),
                     indices.begin() + static_cast<std::ptrdiff_t>(end),
                     [&](std::size_t lhs, std::size_t rhs) {
                         return coordinate(volumes[lhs].bounds.center())
                                < coordinate(volumes[rhs].bounds.center());
                     });
    const std::uint32_t first = build(indices, begin, middle, volumes);
    const std::uint32_t second = build(indices, middle, end, volumes);
    nodes_[nodeIndex] = {
        combine(nodes_[first].bounds, nodes_[second].bounds), first, second, 0, false};
    return nodeIndex;
}

std::optional<std::size_t> WorldSpatialIndex::finestContaining(
    Vec3 position, std::span<const NavigationSnapshotVolume> volumes) const noexcept {
    if (nodes_.empty() || !position.finite())
        return std::nullopt;
    constexpr std::size_t maximumDepth = std::numeric_limits<std::size_t>::digits + 1;
    std::array<std::uint32_t, maximumDepth> pending{};
    std::size_t pendingCount = 1;
    std::optional<std::size_t> best;
    float bestVoxelSize = std::numeric_limits<float>::infinity();
    while (pendingCount != 0) {
        const std::uint32_t index = pending[--pendingCount];
        const Node& node = nodes_[index];
        if (!node.bounds.contains(position))
            continue;
        if (node.leaf) {
            const float voxelSize = volumes[node.volumeIndex].voxelSize;
            if (voxelSize < bestVoxelSize) {
                best = node.volumeIndex;
                bestVoxelSize = voxelSize;
            }
        } else {
            pending[pendingCount++] = node.second;
            pending[pendingCount++] = node.first;
        }
    }
    return best;
}

WorldConnectivityIndex::WorldConnectivityIndex(std::uint64_t worldGeneration,
                                               std::span<const NavigationSnapshotVolume> volumes)
    : worldGeneration_(worldGeneration) {
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(volumes.size());
    for (const auto& volume : volumes)
        nodes.push_back({volume.id, volume.bounds});
    valid_ = graph_.rebuild(nodes);
}

WorldConnectivityIndex::WorldConnectivityIndex(std::uint64_t worldGeneration,
                                               std::span<const NavigationSnapshotVolume> volumes,
                                               std::span<const NavigationPortal> portals)
    : worldGeneration_(worldGeneration) {
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(volumes.size());
    for (const auto& volume : volumes)
        nodes.push_back({volume.id, volume.bounds});
    valid_ = graph_.rebuild(nodes, portals);
}

NavigationRoute WorldConnectivityIndex::route(NavigationTopologyNodeId start,
                                              NavigationTopologyNodeId goal) const {
    NavigationRoute result = graph_.route(start, goal);
    result.topologyGeneration = worldGeneration_;
    return result;
}

std::vector<NavigationPortal> WorldConnectivityIndex::portals() const {
    return graph_.portals();
}

} // namespace beyond_the_stars::detail
