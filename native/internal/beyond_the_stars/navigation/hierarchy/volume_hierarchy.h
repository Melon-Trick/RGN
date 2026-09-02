#pragma once

#include <beyond_the_stars/navigation/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/navigation/spatial/paged_spatial_map.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace beyond_the_stars::detail {

class VolumeHierarchy final {
public:
    void rebuild(const VolumeOccupancyView& occupancy, Int3 dimensions);
    [[nodiscard]] std::size_t update(std::span<const Int3> changedCoordinates,
                                     const VolumeOccupancyView& occupancy);

    [[nodiscard]] std::uint64_t leafMask(Int3 leafCoordinate) const;
    [[nodiscard]] std::size_t layerCount() const noexcept;
    [[nodiscard]] std::uint8_t occupiedChildrenMask(LayerIndex layer, SpatialCode parentCode) const;
    [[nodiscard]] std::uint8_t fullyOccupiedChildrenMask(LayerIndex layer,
                                                         SpatialCode parentCode) const;
    [[nodiscard]] std::vector<HierarchyLayerStats> stats() const;
    [[nodiscard]] std::size_t leafCount() const noexcept;
    [[nodiscard]] const std::vector<std::size_t>& occupiedNodesPerLayer() const noexcept;

private:
    PagedSpatialMap<std::uint64_t> leafMasks_;
    std::vector<PagedSpatialMap<std::uint8_t>> childMasks_;
    std::vector<PagedSpatialMap<std::uint8_t>> fullChildMasks_;
    std::vector<std::size_t> occupiedNodesPerLayer_;
};

} // namespace beyond_the_stars::detail
