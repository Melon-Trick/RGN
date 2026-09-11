#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/hierarchy/volume_hierarchy.h>
#include <beyond_the_stars/world/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/world/spatial/paged_spatial_map.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars::detail {
namespace {
// Pack the local XYZ coordinates of an octant (1 bit/axis) or leaf (2 bits/axis).
// Convert before masking so integer promotions cannot introduce signed shifts.
unsigned localIndex(Int3 coordinate, unsigned bitsPerAxis) noexcept {
    const unsigned mask = (1U << bitsPerAxis) - 1U;
    return (static_cast<unsigned>(coordinate.x) & mask)
           | ((static_cast<unsigned>(coordinate.y) & mask) << bitsPerAxis)
           | ((static_cast<unsigned>(coordinate.z) & mask) << (2U * bitsPerAxis));
}
} // namespace

void VolumeHierarchy::rebuild(const VolumeOccupancyView& occupancy, Int3 dimensions) {
    std::unordered_set<Int3, Int3Hash> occupied;
    occupied.reserve(occupancy.size());
    occupancy.forEachOccupied([&](Int3 coordinate) { occupied.insert(coordinate); });
    PagedSpatialMap<std::uint64_t> leafMasks;
    for (const Int3 coordinate : occupied) {
        const Int3 leaf{coordinate.x / 4, coordinate.y / 4, coordinate.z / 4};
        const unsigned bit = localIndex(coordinate, 2);
        const SpatialCode code = spatialEncode(leaf);
        leafMasks.set(code, leafMasks.get(code).value_or(0) | (std::uint64_t{1} << bit));
    }

    std::vector<PagedSpatialMap<std::uint8_t>> childMasks;
    std::vector<PagedSpatialMap<std::uint8_t>> fullChildMasks;
    std::vector<std::size_t> occupiedNodesPerLayer;
    std::unordered_set<Int3, Int3Hash> current = occupied;
    std::unordered_set<Int3, Int3Hash> fullyOccupied = occupied;
    std::uint32_t scale = 1;
    const auto maximumDimension =
        static_cast<std::uint32_t>(std::max({dimensions.x, dimensions.y, dimensions.z}));
    while (scale < maximumDimension) {
        PagedSpatialMap<std::uint8_t> layerChildMasks;
        PagedSpatialMap<std::uint8_t> layerFullChildMasks;
        std::unordered_set<Int3, Int3Hash> parents;
        parents.reserve(current.size());
        for (const Int3 node : current) {
            const Int3 parent{node.x / 2, node.y / 2, node.z / 2};
            const unsigned child = localIndex(node, 1);
            const SpatialCode code = spatialEncode(parent);
            layerChildMasks.set(
                code,
                static_cast<std::uint8_t>(layerChildMasks.get(code).value_or(0) | (1U << child)));
            parents.insert(parent);
        }
        for (const Int3 node : fullyOccupied) {
            const Int3 parent{node.x / 2, node.y / 2, node.z / 2};
            const unsigned child = localIndex(node, 1);
            const SpatialCode code = spatialEncode(parent);
            layerFullChildMasks.set(code,
                                    static_cast<std::uint8_t>(
                                        layerFullChildMasks.get(code).value_or(0) | (1U << child)));
        }
        std::unordered_set<Int3, Int3Hash> fullParents;
        fullParents.reserve(layerFullChildMasks.size());
        layerFullChildMasks.forEach([&](SpatialCode code, std::uint8_t mask) {
            if (mask == 0xFFU)
                fullParents.insert(spatialDecode(code));
        });
        occupiedNodesPerLayer.push_back(layerChildMasks.size());
        childMasks.push_back(std::move(layerChildMasks));
        fullChildMasks.push_back(std::move(layerFullChildMasks));
        current = std::move(parents);
        fullyOccupied = std::move(fullParents);
        scale *= 2U;
    }
    leafMasks_.swap(leafMasks);
    childMasks_.swap(childMasks);
    fullChildMasks_.swap(fullChildMasks);
    occupiedNodesPerLayer_.swap(occupiedNodesPerLayer);
}

std::size_t VolumeHierarchy::update(std::span<const Int3> changedCoordinates,
                                    const VolumeOccupancyView& occupancy) {
    if (changedCoordinates.empty())
        return 0;
    std::size_t touched{};
    const std::unordered_set<Int3, Int3Hash> unique(changedCoordinates.begin(),
                                                    changedCoordinates.end());
    for (const Int3 coordinate : unique) {
        const Int3 leaf{coordinate.x / 4, coordinate.y / 4, coordinate.z / 4};
        const SpatialCode leafCode = spatialEncode(leaf);
        const unsigned bit = localIndex(coordinate, 2);
        std::uint64_t mask = leafMasks_.get(leafCode).value_or(0);
        if (occupancy.occupied(coordinate))
            mask |= std::uint64_t{1} << bit;
        else
            mask &= ~(std::uint64_t{1} << bit);
        if (mask == 0)
            static_cast<void>(leafMasks_.erase(leafCode));
        else
            leafMasks_.set(leafCode, mask);

        Int3 child = coordinate;
        bool occupiedChild = occupancy.occupied(coordinate);
        bool fullChild = occupiedChild;
        for (std::size_t layer = 0; layer < childMasks_.size(); ++layer) {
            const Int3 parent{child.x / 2, child.y / 2, child.z / 2};
            const unsigned childIndex = localIndex(child, 1);
            const auto childBit = static_cast<std::uint8_t>(1U << childIndex);
            const SpatialCode parentCode = spatialEncode(parent);

            std::uint8_t occupiedMask = childMasks_[layer].get(parentCode).value_or(0);
            if (occupiedChild)
                occupiedMask |= childBit;
            else
                occupiedMask &= static_cast<std::uint8_t>(~childBit);
            if (occupiedMask == 0)
                static_cast<void>(childMasks_[layer].erase(parentCode));
            else
                childMasks_[layer].set(parentCode, occupiedMask);

            std::uint8_t fullMask = fullChildMasks_[layer].get(parentCode).value_or(0);
            if (fullChild)
                fullMask |= childBit;
            else
                fullMask &= static_cast<std::uint8_t>(~childBit);
            if (fullMask == 0)
                static_cast<void>(fullChildMasks_[layer].erase(parentCode));
            else
                fullChildMasks_[layer].set(parentCode, fullMask);

            occupiedChild = occupiedMask != 0;
            fullChild = fullMask == 0xFFU;
            child = parent;
            ++touched;
        }
    }
    occupiedNodesPerLayer_.resize(childMasks_.size());
    for (std::size_t layer = 0; layer < childMasks_.size(); ++layer)
        occupiedNodesPerLayer_[layer] = childMasks_[layer].size();
    return touched;
}

std::uint64_t VolumeHierarchy::leafMask(Int3 leafCoordinate) const {
    if (leafCoordinate.x < 0 || leafCoordinate.y < 0 || leafCoordinate.z < 0)
        return 0;
    return leafMasks_.get(spatialEncode(leafCoordinate)).value_or(0);
}

std::size_t VolumeHierarchy::layerCount() const noexcept {
    return childMasks_.size();
}

std::uint8_t VolumeHierarchy::occupiedChildrenMask(LayerIndex layer, SpatialCode parentCode) const {
    return layer < childMasks_.size() ? childMasks_[layer].get(parentCode).value_or(0) : 0;
}

std::uint8_t VolumeHierarchy::fullyOccupiedChildrenMask(LayerIndex layer,
                                                        SpatialCode parentCode) const {
    return layer < fullChildMasks_.size() ? fullChildMasks_[layer].get(parentCode).value_or(0) : 0;
}

std::vector<HierarchyLayerStats> VolumeHierarchy::stats() const {
    std::vector<HierarchyLayerStats> result;
    result.reserve(childMasks_.size());
    std::uint32_t scale = 2;
    for (std::size_t layer = 0; layer < childMasks_.size(); ++layer) {
        std::size_t full{};
        fullChildMasks_[layer].forEach([&](SpatialCode code, std::uint8_t mask) {
            static_cast<void>(code);
            full += static_cast<std::size_t>(mask == 0xFFU);
        });
        result.push_back({static_cast<LayerIndex>(layer), scale, childMasks_[layer].size(), full});
        if (scale <= std::numeric_limits<std::uint32_t>::max() / 2U)
            scale *= 2U;
    }
    return result;
}

std::size_t VolumeHierarchy::leafCount() const noexcept {
    return leafMasks_.size();
}

const std::vector<std::size_t>& VolumeHierarchy::occupiedNodesPerLayer() const noexcept {
    return occupiedNodesPerLayer_;
}

} // namespace beyond_the_stars::detail
