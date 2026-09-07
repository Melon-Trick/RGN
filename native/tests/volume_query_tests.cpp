#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <span>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << "FAILED: " << message << '\n';
    return condition;
}

std::vector<beyond_the_stars::Int3> referenceNeighbours(const beyond_the_stars::Volume& volume,
                                                        beyond_the_stars::Int3 coordinate,
                                                        int connectivity,
                                                        float radius) {
    using beyond_the_stars::Int3;
    std::vector<Int3> result;
    if (!volume.contains(coordinate) || !std::isfinite(radius))
        return result;
    for (int z = -1; z <= 1; ++z)
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x) {
                const int axes = (x != 0) + (y != 0) + (z != 0);
                if (axes == 0 || (connectivity == 6 && axes != 1)
                    || (connectivity == 18 && axes == 3))
                    continue;
                const Int3 neighbour = coordinate + Int3{x, y, z};
                if (volume.traversable(neighbour, radius))
                    result.push_back(neighbour);
            }
    return result;
}

bool neighbourContract(const beyond_the_stars::Volume& volume) {
    using beyond_the_stars::Int3;
    constexpr Int3 sentinel{-1234, -5678, -9012};
    std::array<Int3, 28> guarded;
    guarded.front() = sentinel;
    guarded.back() = sentinel;
    const std::span<Int3, 26> storage(guarded.data() + 1, 26);
    bool ok = true;
    for (const auto coordinate : {Int3{1, 1, 1},
                                  Int3{0, 0, 0},
                                  Int3{2, 2, 2},
                                  Int3{3, 3, 3},
                                  Int3{-1, 1, 1},
                                  Int3{4, 4, 4}})
        for (const auto connectivity : {6, 18, 26, -1, 0, 7, 99})
            for (const auto radius : {-1.0F,
                                      0.0F,
                                      0.25F,
                                      0.8F,
                                      std::numeric_limits<float>::infinity(),
                                      std::numeric_limits<float>::quiet_NaN()}) {
                const auto expected = referenceNeighbours(volume, coordinate, connectivity, radius);
                const auto actual =
                    volume.freeNeighbours(coordinate, storage, connectivity, radius);
                ok &=
                    require(std::ranges::equal(actual, expected),
                            "buffered neighbours must preserve filtering and deterministic order");
                ok &= require(actual.empty() || actual.data() == storage.data(),
                              "neighbour result must borrow the caller's buffer");
                ok &= require(guarded.front() == sentinel && guarded.back() == sentinel,
                              "neighbour collection must not write outside its 26-slot buffer");
            }
    return ok;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const auto local = Volume::empty({{0.0F, 0.0F, 0.0F}, {3.0F, 3.0F, 3.0F}});
    if (!local)
        return EXIT_FAILURE;
    const Int3 center{1, 1, 1};
    std::array<Int3, 26> neighbours;
    ok &= require(local.volume->freeNeighbours(center, neighbours, 6).size() == 6,
                  "six-connectivity must return cardinal neighbours only");
    ok &= require(local.volume->freeNeighbours(center, neighbours, 18).size() == 18,
                  "eighteen-connectivity must exclude corner neighbours");
    ok &= require(local.volume->freeNeighbours(center, neighbours, 26).size() == 26,
                  "twenty-six-connectivity must return every adjacent voxel");
    ok &= require(local.volume->freeNeighbours({-1, 1, 1}, neighbours).empty(),
                  "neighbour queries must reject coordinates outside the grid");
    ok &= neighbourContract(*local.volume);
    ok &= require(local.volume->closestFree(local.volume->voxelCenter(center), 0.0F, 1) == center,
                  "free-origin fast path must preserve an exact one-visit budget");
    ok &=
        require(!local.volume->closestFree(
                    local.volume->voxelCenter(center), std::numeric_limits<float>::quiet_NaN(), 1),
                "free-origin fast path must not bypass radius validation");

    ok &= require(local.volume->setOccupied(center, true),
                  "the closest-free fixture must block its origin");
    ok &= neighbourContract(*local.volume);
    const Vec3 blockedCenter = local.volume->voxelCenter(center);
    ok &= require(!local.volume->closestFree(blockedCenter, 0.0F, 1),
                  "the closest-free budget must count the origin");
    const auto nearest = local.volume->closestFree(blockedCenter, 0.0F, 2);
    ok &= require(nearest && *nearest == Int3{2, 1, 1},
                  "closest-free search must honor an exact visit budget");
    ok &= require(!local.volume->closestFree({0.0F, 0.0F, 0.0F}, 0.0F, 0),
                  "a zero closest-free budget must reject the query");

    const auto reachability = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!reachability)
        return EXIT_FAILURE;
    for (std::int32_t z = 0; z < 4; ++z)
        for (std::int32_t y = 0; y < 4; ++y)
            ok &= require(reachability.volume->setOccupied(Int3{1, y, z}, true),
                          "the reachability fixture wall must be created");

    const std::uint64_t revisionBeforeBudgetFailure = reachability.volume->revision();
    const Vec3 seed{0.5F, 0.5F, 0.5F};
    const auto budgetFailure =
        reachability.volume->retainReachableFrom(std::span<const Vec3>{&seed, 1}, 0.0F, 63);
    ok &= require(budgetFailure.status == ReachabilityPruneStatus::budgetExceeded
                      && reachability.volume->revision() == revisionBeforeBudgetFailure,
                  "reachability budget failures must not mutate the volume");

    const auto pruned =
        reachability.volume->retainReachableFrom(std::span<const Vec3>{&seed, 1}, 0.0F, 64);
    if (!pruned || pruned.reachableVoxelCount != 16 || pruned.prunedVoxelCount != 32)
        std::cerr << "reachability status=" << static_cast<int>(pruned.status)
                  << " reachable=" << pruned.reachableVoxelCount
                  << " pruned=" << pruned.prunedVoxelCount << '\n';
    ok &= require(pruned && pruned.reachableVoxelCount == 16 && pruned.prunedVoxelCount == 32
                      && reachability.volume->occupied({2, 1, 1}),
                  "reachability must prune only the disconnected free component");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
