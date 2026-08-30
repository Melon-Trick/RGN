#include <beyond_the_stars/navigation/navigation.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <optional>
#include <queue>
#include <span>
#include <unordered_set>

namespace {

using Clock = std::chrono::steady_clock;
using beyond_the_stars::Int3;
using beyond_the_stars::Int3Hash;
using beyond_the_stars::Vec3;
using beyond_the_stars::Volume;

constexpr std::array<Int3, 6> cardinalDirections{{
    {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
    {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};

std::optional<Int3> perVoxelLockBaseline(
    const Volume& volume, Vec3 point, std::size_t maximumVisited) {
    const auto origin = volume.worldToVoxel(
        volume.navigationBounds().closestPoint(point));
    if (!origin || maximumVisited == 0) return std::nullopt;
    std::queue<Int3> pending;
    std::unordered_set<Int3, Int3Hash> visited;
    pending.push(*origin);
    visited.insert(*origin);
    while (!pending.empty()) {
        const Int3 current = pending.front();
        pending.pop();
        if (volume.traversable(current)) return current;
        for (const Int3 direction : cardinalDirections) {
            if (visited.size() >= maximumVisited) break;
            const Int3 next = current + direction;
            if (volume.contains(next) && visited.insert(next).second)
                pending.push(next);
        }
    }
    return std::nullopt;
}

template <typename Operation>
double meanMicroseconds(std::size_t iterations, Operation&& operation) {
    const auto start = Clock::now();
    for (std::size_t iteration = 0; iteration < iterations; ++iteration)
        operation();
    return std::chrono::duration<double, std::micro>(
               Clock::now() - start).count() /
           static_cast<double>(iterations);
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    constexpr std::size_t volumeVoxelCount =
        std::size_t{32} * 32U * 32U;
    const auto local = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {32.0F, 32.0F, 32.0F}},
        {1.0F, 0.0F, volumeVoxelCount});
    if (!local || local.volume->setOccupied(
                      {{12.001F, 12.001F, 12.001F},
                       {19.999F, 19.999F, 19.999F}},
                      true) == 0)
        return EXIT_FAILURE;

    constexpr std::size_t iterations = 200;
    const Vec3 blockedPoint{15.5F, 15.5F, 15.5F};
    std::size_t checksum{};
    const double baselineMicroseconds = meanMicroseconds(iterations, [&] {
        const auto result = perVoxelLockBaseline(
            *local.volume, blockedPoint, volumeVoxelCount);
        if (result) checksum += static_cast<std::size_t>(result->x + 1);
    });
    const double componentMicroseconds = meanMicroseconds(iterations, [&] {
        const auto result = local.volume->closestFree(
            blockedPoint, 0.0F, volumeVoxelCount);
        if (result) checksum += static_cast<std::size_t>(result->x + 1);
    });
    const auto baselineResult = perVoxelLockBaseline(
        *local.volume, blockedPoint, volumeVoxelCount);
    const auto componentResult = local.volume->closestFree(
        blockedPoint, 0.0F, volumeVoxelCount);

    const auto reachability = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {32.0F, 32.0F, 32.0F}},
        {1.0F, 0.0F, volumeVoxelCount});
    if (!reachability || reachability.volume->setOccupied(
                             {{16.001F, 0.001F, 0.001F},
                              {16.999F, 31.999F, 31.999F}},
                             true) == 0)
        return EXIT_FAILURE;
    const Vec3 seed{0.5F, 0.5F, 0.5F};
    const auto reachabilityStart = Clock::now();
    const auto pruned = reachability.volume->retainReachableFrom(
        std::span<const Vec3>{&seed, 1}, 0.0F, volumeVoxelCount);
    const double reachabilityMilliseconds =
        std::chrono::duration<double, std::milli>(
            Clock::now() - reachabilityStart).count();

    const bool valid = baselineResult && componentResult &&
        *baselineResult == *componentResult && pruned &&
        pruned.reachableVoxelCount == std::size_t{16} * 32U * 32U &&
        pruned.prunedVoxelCount == std::size_t{15} * 32U * 32U &&
        checksum != 0;
    std::cout << std::fixed << std::setprecision(2)
              << "closest_free_per_voxel_lock_us="
              << baselineMicroseconds << '\n'
              << "closest_free_component_us=" << componentMicroseconds << '\n'
              << "closest_free_speedup="
              << baselineMicroseconds / componentMicroseconds << "x\n"
              << "reachability_ms=" << reachabilityMilliseconds << '\n'
              << "reachable_voxels=" << pruned.reachableVoxelCount << '\n'
              << "pruned_voxels=" << pruned.prunedVoxelCount << '\n';
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
