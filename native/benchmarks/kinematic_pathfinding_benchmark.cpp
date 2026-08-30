#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <ratio>

namespace {

using namespace beyond_the_stars;
using Clock = std::chrono::steady_clock;

struct BenchmarkResult {
    double totalMicroseconds{};
    std::size_t successfulQueries{};
    std::size_t pointChecksum{};
    std::size_t expandedNodeChecksum{};
    double costChecksum{};
};

BenchmarkResult runQueries(const Volume& volume,
                           Vec3 start,
                           Vec3 goal,
                           const QueryOptions& options,
                           std::size_t iterations) {
    for (std::size_t index = 0; index < 5; ++index)
        if (!NavigationPlanner::findPath(volume, start, goal, options))
            return {};

    BenchmarkResult result;
    const auto begin = Clock::now();
    for (std::size_t index = 0; index < iterations; ++index) {
        const PathResult path = NavigationPlanner::findPath(volume, start, goal, options);
        if (!path)
            continue;
        ++result.successfulQueries;
        result.pointChecksum += path.path.points.size();
        result.expandedNodeChecksum += path.path.expandedNodes;
        result.costChecksum += static_cast<double>(path.path.cost);
    }
    result.totalMicroseconds =
        std::chrono::duration<double, std::micro>(Clock::now() - begin).count();
    return result;
}

} // namespace

int main() {
    constexpr std::size_t iterations = 200;

    const auto detourVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {20.0F, 10.0F, 3.0F}}, {1.0F, 0.0F, 100'000});
    if (!detourVolume)
        return EXIT_FAILURE;
    detourVolume.volume->setOccupied({{8.0F, 2.0F, 0.0F}, {9.0F, 7.0F, 3.0F}}, true);

    QueryOptions detourOptions;
    detourOptions.search.algorithm = SearchAlgorithm::kinematicAStar;
    detourOptions.kinematic.initialDirection = {1.0F, 0.0F, 0.0F};
    detourOptions.kinematic.minimumTurningRadius = 1.0F;
    detourOptions.search.maximumExpandedNodes = 100'000;
    detourOptions.hierarchy.enabled = false;
    const BenchmarkResult detour = runQueries(
        *detourVolume.volume, {1.5F, 4.5F, 1.5F}, {18.5F, 4.5F, 1.5F}, detourOptions, iterations);

    const auto reverseVolume =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {10.0F, 5.0F, 5.0F}}, {1.0F, 0.0F, 8'192});
    if (!reverseVolume)
        return EXIT_FAILURE;
    for (int x = 0; x < 10; ++x) {
        for (int y = 0; y < 5; ++y) {
            for (int z = 0; z < 5; ++z) {
                if (y != 2 || z != 2)
                    reverseVolume.volume->setOccupied(Int3{x, y, z}, true);
            }
        }
    }

    QueryOptions reverseOptions = detourOptions;
    reverseOptions.kinematic.allowReverse = true;
    reverseOptions.kinematic.minimumTurningRadius = 2.0F;
    const BenchmarkResult reverse = runQueries(
        *reverseVolume.volume, {8.5F, 2.5F, 2.5F}, {1.5F, 2.5F, 2.5F}, reverseOptions, iterations);

    std::cout << "iterations=" << iterations << '\n'
              << "detour_successful=" << detour.successfulQueries << '\n'
              << "detour_average_us=" << detour.totalMicroseconds / static_cast<double>(iterations)
              << '\n'
              << "detour_point_checksum=" << detour.pointChecksum << '\n'
              << "detour_expanded_checksum=" << detour.expandedNodeChecksum << '\n'
              << "detour_cost_checksum=" << detour.costChecksum << '\n'
              << "reverse_successful=" << reverse.successfulQueries << '\n'
              << "reverse_average_us="
              << reverse.totalMicroseconds / static_cast<double>(iterations) << '\n'
              << "reverse_point_checksum=" << reverse.pointChecksum << '\n'
              << "reverse_expanded_checksum=" << reverse.expandedNodeChecksum << '\n'
              << "reverse_cost_checksum=" << reverse.costChecksum << '\n';

    return detour.successfulQueries == iterations && reverse.successfulQueries == iterations
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}
