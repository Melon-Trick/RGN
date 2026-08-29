#include <beyond_the_stars/navigation/navigation.h>

#include <cstdlib>
#include <iostream>
#include <span>

namespace {

bool require(bool condition, const char* message) {
    if (!condition) std::cerr << "FAILED: " << message << '\n';
    return condition;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const auto local = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {3.0F, 3.0F, 3.0F}});
    if (!local) return EXIT_FAILURE;
    const Int3 center{1, 1, 1};
    ok &= require(local.volume->freeNeighbours(center, 6).size() == 6,
                  "six-connectivity must return cardinal neighbours only");
    ok &= require(local.volume->freeNeighbours(center, 18).size() == 18,
                  "eighteen-connectivity must exclude corner neighbours");
    ok &= require(local.volume->freeNeighbours(center, 26).size() == 26,
                  "twenty-six-connectivity must return every adjacent voxel");
    ok &= require(local.volume->freeNeighbours({-1, 1, 1}).empty(),
                  "neighbour queries must reject coordinates outside the grid");

    ok &= require(local.volume->setOccupied(center, true),
                  "the closest-free fixture must block its origin");
    const Vec3 blockedCenter = local.volume->voxelCenter(center);
    ok &= require(!local.volume->closestFree(blockedCenter, 0.0F, 1),
                  "the closest-free budget must count the origin");
    const auto nearest = local.volume->closestFree(blockedCenter, 0.0F, 2);
    ok &= require(nearest && *nearest == Int3{2, 1, 1},
                  "closest-free search must honor an exact visit budget");
    ok &= require(!local.volume->closestFree(
                      {0.0F, 0.0F, 0.0F}, 0.0F, 0),
                  "a zero closest-free budget must reject the query");

    const auto reachability = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}});
    if (!reachability) return EXIT_FAILURE;
    for (std::int32_t z = 0; z < 4; ++z)
        for (std::int32_t y = 0; y < 4; ++y)
            ok &= require(
                reachability.volume->setOccupied(Int3{1, y, z}, true),
                "the reachability fixture wall must be created");

    const std::uint64_t revisionBeforeBudgetFailure =
        reachability.volume->revision();
    const Vec3 seed{0.5F, 0.5F, 0.5F};
    const auto budgetFailure =
        reachability.volume->retainReachableFrom(
            std::span<const Vec3>{&seed, 1}, 0.0F, 63);
    ok &= require(
        budgetFailure.status == ReachabilityPruneStatus::budgetExceeded &&
            reachability.volume->revision() == revisionBeforeBudgetFailure,
        "reachability budget failures must not mutate the volume");

    const auto pruned =
        reachability.volume->retainReachableFrom(
            std::span<const Vec3>{&seed, 1}, 0.0F, 64);
    if (!pruned || pruned.reachableVoxelCount != 16 ||
        pruned.prunedVoxelCount != 32)
        std::cerr << "reachability status="
                  << static_cast<int>(pruned.status)
                  << " reachable=" << pruned.reachableVoxelCount
                  << " pruned=" << pruned.prunedVoxelCount << '\n';
    ok &= require(pruned && pruned.reachableVoxelCount == 16 &&
                      pruned.prunedVoxelCount == 32 &&
                      reachability.volume->occupied({2, 1, 1}),
                  "reachability must prune only the disconnected free component");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
