#include <rgn/world/clearance/voxel_obstacle_distance.h>
#include <rgn/world/spatial/voxel_page_layout.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {

struct CountedOccupancy {
    rgn::Int3 dimensions;
    std::vector<rgn::Int3> obstacles;
    std::vector<bool> cells;
    mutable std::uint64_t probes{};
    mutable std::uint64_t rowProbes{};

    explicit CountedOccupancy(rgn::Int3 size)
        : dimensions(size), cells(static_cast<std::size_t>(size.x * size.y * size.z)) {}

    void insert(rgn::Int3 cell) {
        const auto index =
            static_cast<std::size_t>((cell.z * dimensions.y + cell.y) * dimensions.x + cell.x);
        if (!cells[index])
            obstacles.push_back(cell);
        cells[index] = true;
    }
    [[nodiscard]] bool empty() const noexcept {
        return obstacles.empty();
    }
    [[nodiscard]] bool occupied(rgn::Int3 cell) const noexcept {
        ++probes;
        return cells[static_cast<std::size_t>((cell.z * dimensions.y + cell.y) * dimensions.x
                                              + cell.x)];
    }
    [[nodiscard]] rgn::VoxelPageLayout::RowMask occupiedRowMask(rgn::Int3 row) const noexcept {
        ++rowProbes;
        rgn::VoxelPageLayout::RowMask mask{};
        for (std::int32_t x = 0; x < rgn::VoxelPageLayout::width; ++x) {
            const auto cellX = row.x + x;
            if (cellX < dimensions.x
                && cells[static_cast<std::size_t>((row.z * dimensions.y + row.y) * dimensions.x
                                                  + cellX)])
                mask |= static_cast<rgn::VoxelPageLayout::RowMask>(1U << x);
        }
        return mask;
    }
};
static_assert(rgn::detail::ReadonlyVoxelOccupancy<CountedOccupancy>);

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

// Independent oracle enumerates the occupied boxes, never the candidate's rows.
float oracle(rgn::Vec3 point,
             rgn::Int3 cell,
             float maximum,
             float size,
             rgn::Vec3 origin,
             const CountedOccupancy& occupancy) {
    const auto radius = static_cast<std::int32_t>(std::ceil(maximum / size)) + 1;
    float result = maximum;
    for (const auto obstacle : occupancy.obstacles) {
        if (std::abs(obstacle.x - cell.x) > radius || std::abs(obstacle.y - cell.y) > radius
            || std::abs(obstacle.z - cell.z) > radius)
            continue;
        result = std::min(
            result,
            rgn::distance(
                point, rgn::detail::gridVoxelBounds(origin, size, obstacle).closestPoint(point)));
    }
    return result;
}

bool differential() {
    using namespace rgn;
    constexpr Int3 dimensions{9, 11, 7};
    std::uint32_t random = 73;
    const auto next = [&] {
        random = random * 1664525U + 1013904223U;
        return random;
    };
    std::uint64_t checked{};
    // Ordinary, non-dyadic, underflowing and overflowing squared distances. These
    // are kernel units; public Volume admission is exercised by historical tests.
    for (const float size : {0x1p-80F, 0x1p-60F, .015625F, .1F, 1.F, 3.7F, 128.F, 0x1p60F}) {
        for (const bool translated : {false, true}) {
            const Vec3 origin = translated ? Vec3{13, -7, 29} * size : Vec3{};
            for (const int density : {0, 1, 3, 9}) {
                CountedOccupancy occupancy(dimensions);
                for (int z = 0; z < dimensions.z; ++z)
                    for (int y = 0; y < dimensions.y; ++y)
                        for (int x = 0; x < dimensions.x; ++x)
                            if (density && next() % static_cast<unsigned>(density * 5) == 0)
                                occupancy.insert({x, y, z});
                for (int trial = 0; trial < 200; ++trial) {
                    const Int3 cell{static_cast<int>(next() % 9),
                                    static_cast<int>(next() % 11),
                                    static_cast<int>(next() % 7)};
                    const float fraction = trial % 4 == 0   ? .5F
                                           : trial % 4 == 1 ? 0.F
                                           : trial % 4 == 2 ? .999999F
                                                            : .3125F;
                    const Vec3 point = origin
                                       + Vec3{static_cast<float>(cell.x) + fraction,
                                              static_cast<float>(cell.y) + fraction,
                                              static_cast<float>(cell.z) + fraction}
                                             * size;
                    const auto bounds = Aabb{origin, origin + Vec3{9, 11, 7} * size};
                    const float maximum = std::min({3.125F * size,
                                                    point.x - bounds.min.x,
                                                    bounds.max.x - point.x,
                                                    point.y - bounds.min.y,
                                                    bounds.max.y - point.y,
                                                    point.z - bounds.min.z,
                                                    bounds.max.z - point.z});
                    for (const float limit :
                         {maximum, std::nextafter(maximum, 0.F), maximum * .25F}) {
                        const float expected = oracle(point, cell, limit, size, origin, occupancy);
                        const float actual = detail::voxelObstacleDistance(
                            point, cell, limit, size, dimensions, origin, occupancy);
                        if (!require(std::bit_cast<std::uint32_t>(actual)
                                         == std::bit_cast<std::uint32_t>(expected),
                                     "clearance must match the occupied-box oracle bit for bit"))
                            return false;
                        ++checked;
                    }
                }
                std::reverse(occupancy.obstacles.begin(), occupancy.obstacles.end());
                const Vec3 point = origin + Vec3{4.5F, 5.5F, 3.5F} * size;
                const float expected = oracle(point, {4, 5, 3}, 3 * size, size, origin, occupancy);
                if (!require(detail::voxelObstacleDistance(
                                 point, {4, 5, 3}, 3 * size, size, dimensions, origin, occupancy)
                                 == expected,
                             "obstacle enumeration order must not change clearance"))
                    return false;
            }
        }
    }
    std::cout << "bit_exact_queries=" << checked << '\n';
    return true;
}

bool pruningAndTransitions() {
    using namespace rgn;
    constexpr Int3 dimensions{33, 33, 33};
    constexpr Int3 cell{16, 16, 16};
    constexpr Vec3 point{16.5F, 16.5F, 16.5F};
    CountedOccupancy empty(dimensions);
    bool ok =
        require(detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, empty) == 12.F
                    && empty.probes == 0,
                "empty snapshot must require no occupancy probes");
    empty.insert({16, 17, 16});
    const auto snapshot = empty;
    const float result =
        detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, empty);
    // Before row pruning this performs 27^3 occupied() calls (19,683). The bound
    // allows fewer than half without depending on elapsed time or machine speed.
    ok &= require(result == .5F && empty.probes < 19683 / 2,
                  "a nearby obstacle must prune provably irrelevant rows");
    std::cout << "nearby_obstacle_probes=" << empty.probes << " exhaustive_probes=19683\n";
    ok &= require(empty.probes == 0 && empty.rowProbes < 6737 / 2,
                  "page masks must replace per-cell occupancy probes in exact clearance");
    std::cout << "nearby_obstacle_row_probes=" << empty.rowProbes << '\n';
    empty = CountedOccupancy(dimensions);
    ok &= require(
        detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, empty) == 12.F
            && detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, snapshot)
                   == .5F,
        "different borrowed snapshots must not share a cached verdict");
    // Equality must not make a nextafter-sized improvement disappear.
    for (const float maximum : {.5F, std::nextafter(.5F, 1.F), std::nextafter(.5F, 0.F)})
        ok &= require(
            detail::voxelObstacleDistance(point, cell, maximum, 1.F, dimensions, {}, snapshot)
                == std::min(maximum, .5F),
            "inclusive row bound must retain rounded ties");
    return ok;
}

} // namespace

int main() {
    const bool differentialOk = differential();
    const bool pruningOk = pruningAndTransitions();
    return differentialOk && pruningOk ? EXIT_SUCCESS : EXIT_FAILURE;
}
