#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/build/ground_builder.h>
#include <beyond_the_stars/navigation/ground/query/ground_query_mesh.h>
#include <beyond_the_stars/navigation/ground/query/ground_query_status.h>
#include <beyond_the_stars/world/hierarchy/volume_hierarchy.h>
#include <beyond_the_stars/world/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/world/spatial/paged_voxel_counter.h>
#include <beyond_the_stars/world/spatial/paged_voxel_set.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>

namespace {
bool groundMasks() {
    // Decimal anchors also protect the on-disk tile/state identifiers and flag values.
    static_assert(BTS_GROUND_QUERY_NAVMESH_MAGIC == 1145979222);
    static_assert(BTS_GROUND_QUERY_NAVMESH_STATE_MAGIC == 1145982291);
    static_assert(BTS_GROUND_BUILD_SPAN_MAX_HEIGHT == 8191);
    const std::array<unsigned, 9> details{BTS_GROUND_QUERY_WRONG_MAGIC,
                                          BTS_GROUND_QUERY_WRONG_VERSION,
                                          BTS_GROUND_QUERY_OUT_OF_MEMORY,
                                          BTS_GROUND_QUERY_INVALID_PARAM,
                                          BTS_GROUND_QUERY_BUFFER_TOO_SMALL,
                                          BTS_GROUND_QUERY_OUT_OF_NODES,
                                          BTS_GROUND_QUERY_PARTIAL_RESULT,
                                          BTS_GROUND_QUERY_ALREADY_OCCUPIED,
                                          BTS_GROUND_QUERY_QUERY_ABORTED};
    for (unsigned value = 0, weight = 1; value < details.size(); ++value, weight *= 2)
        if (details[value] != weight)
            return false;
    if (BTS_GROUND_QUERY_FAILURE != 2147483648U || BTS_GROUND_QUERY_SUCCESS != 1073741824U
        || BTS_GROUND_QUERY_IN_PROGRESS != 536870912U)
        return false;

    for (unsigned packed = 0; packed < 256; ++packed) {
        btsGroundQueryPoly polygon{};
        polygon.areaAndtype = static_cast<unsigned char>(packed);
        if (polygon.getArea() != packed % 64 || polygon.getType() != packed / 64)
            return false;
        for (unsigned input = 0; input < 256; ++input) {
            polygon.areaAndtype = static_cast<unsigned char>(packed);
            polygon.setArea(static_cast<unsigned char>(input));
            if (polygon.areaAndtype != (packed / 64) * 64 + input % 64)
                return false;
            polygon.areaAndtype = static_cast<unsigned char>(packed);
            polygon.setType(static_cast<unsigned char>(input));
            if (polygon.areaAndtype != packed % 64 + (input % 4) * 64)
                return false;
        }
        for (int edge = 0, divisor = 1; edge < 3; ++edge, divisor *= 4)
            if (btsGroundQueryGetDetailTriEdgeFlags(static_cast<unsigned char>(packed), edge)
                != static_cast<int>(packed) / divisor % 4)
                return false;
    }
    // Every six-bit neighbor value, preserving all three other connection fields.
    for (unsigned background = 0; background < 64; ++background)
        for (int direction = 0; direction < 4; ++direction)
            for (int neighbor = 0; neighbor < 64; ++neighbor) {
                btsGroundBuildCompactSpan span{};
                span.con = (background * 266305U) & 0x00FFFFFFU; // 1 + 64 + 4096 + 262144
                btsGroundBuildSetCon(span, direction, neighbor);
                for (int other = 0; other < 4; ++other)
                    if (btsGroundBuildGetCon(span, other)
                        != (other == direction ? neighbor : static_cast<int>(background)))
                        return false;
            }
    const std::array<int, 4> xs{-1, 0, 1, 0}, zs{0, 1, 0, -1};
    for (int direction = 0; direction < 4; ++direction) {
        const auto index = static_cast<std::size_t>(direction);
        if (btsGroundBuildGetDirOffsetX(direction) != xs[index]
            || btsGroundBuildGetDirOffsetZ(direction) != zs[index]
            || btsGroundBuildGetDirForOffset(xs[index], zs[index]) != direction)
            return false;
    }
    return true;
}

bool hierarchyMatches(const beyond_the_stars::detail::VolumeHierarchy& hierarchy,
                      const beyond_the_stars::PagedVoxelSet& occupied) {
    using namespace beyond_the_stars;
    if (hierarchy.layerCount() != 4)
        return false;
    for (int z = 0; z < 2; ++z)
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 3; ++x) {
                std::uint64_t expected = 0, weight = 1;
                for (int localZ = 0; localZ < 4; ++localZ)
                    for (int localY = 0; localY < 4; ++localY)
                        for (int localX = 0; localX < 4; ++localX, weight *= 2)
                            if (occupied.contains({4 * x + localX, 4 * y + localY, 4 * z + localZ}))
                                expected += weight;
                if (hierarchy.leafMask({x, y, z}) != expected)
                    return false;
            }
    // Brute-force voxel counts, independent of the hierarchy's bit packing/propagation.
    for (unsigned layer = 0, scale = 1; layer < 4; ++layer, scale *= 2) {
        const int childSize = static_cast<int>(scale);
        const int parentSize = childSize * 2;
        for (int z = 0; z * parentSize < 5; ++z)
            for (int y = 0; y * parentSize < 7; ++y)
                for (int x = 0; x * parentSize < 9; ++x) {
                    unsigned expectedOccupied = 0, expectedFull = 0, weight = 1;
                    for (int dz = 0; dz < 2; ++dz)
                        for (int dy = 0; dy < 2; ++dy)
                            for (int dx = 0; dx < 2; ++dx, weight *= 2) {
                                unsigned count = 0;
                                for (int vz = 0; vz < childSize; ++vz)
                                    for (int vy = 0; vy < childSize; ++vy)
                                        for (int vx = 0; vx < childSize; ++vx)
                                            count += static_cast<unsigned>(occupied.contains(
                                                {x * parentSize + dx * childSize + vx,
                                                 y * parentSize + dy * childSize + vy,
                                                 z * parentSize + dz * childSize + vz}));
                                if (count != 0)
                                    expectedOccupied += weight;
                                if (count == scale * scale * scale)
                                    expectedFull += weight;
                            }
                    const SpatialCode code = spatialEncode({x, y, z});
                    if (hierarchy.occupiedChildrenMask(static_cast<LayerIndex>(layer), code)
                            != expectedOccupied
                        || hierarchy.fullyOccupiedChildrenMask(static_cast<LayerIndex>(layer), code)
                               != expectedFull)
                        return false;
                }
    }
    return true;
}

bool hierarchyMasks() {
    using namespace beyond_the_stars;
    PagedVoxelSet occupied;
    const PagedVoxelCounter dynamic;
    const detail::VolumeOccupancyView view(occupied, dynamic);
    detail::VolumeHierarchy incremental;
    incremental.rebuild(view, {9, 7, 5});
    // Coprime permutation crosses leaf/octant boundaries; fill completely, then empty.
    for (int phase = 0; phase < 2; ++phase)
        for (int index = 0; index < 315; ++index) {
            const int cell = index * 137 % 315;
            const Int3 coordinate{cell % 9, cell / 9 % 7, cell / 63};
            if (phase == 0)
                static_cast<void>(occupied.insert(coordinate));
            else
                static_cast<void>(occupied.erase(coordinate));
            const std::array changes{coordinate, coordinate};
            if (incremental.update(changes, view) != 4)
                return false;
            detail::VolumeHierarchy rebuilt;
            rebuilt.rebuild(view, {9, 7, 5});
            if (!hierarchyMatches(incremental, occupied) || !hierarchyMatches(rebuilt, occupied))
                return false;
        }
    return incremental.leafCount() == 0;
}
} // namespace

int main() {
    if (!groundMasks() || !hierarchyMasks()) {
        std::cerr << "packed Ground/hierarchy mask contract failed\n";
        return EXIT_FAILURE;
    }
    std::cout
        << "polygon_updates=131072 connections=16384 hierarchy_states=630 oracles_per_state=2\n";
}
