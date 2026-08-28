#include <BeyondTheStars/BeyondTheStars.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>

namespace {

using Clock = std::chrono::steady_clock;

template <typename Function>
double measureMicroseconds(Function&& function) {
    const auto begin = Clock::now();
    function();
    const auto end = Clock::now();
    return std::chrono::duration<double, std::micro>(end - begin).count();
}

} // namespace

int main() {
    using namespace beyond_the_stars;

    NavigationPlannerRegistry planners;
    NavigationCostRegistry costs;
    NavigationConstraintRegistry constraints;
    NavigationHeuristicRegistry heuristics;
    const auto planner = planners.registerPlanner(
        makeVolumePlannerDescriptor(SearchAlgorithm::aStar));
    if (!planner) return EXIT_FAILURE;

    NavigationQueryCompiler compiler{planners, costs, constraints, heuristics};
    NavigationPipelineRequest request;
    request.planner = *planner;
    request.options.search.algorithm = SearchAlgorithm::aStar;
    request.options.search.maximumExpandedNodes = 100'000;
    request.options.hierarchy.enabled = false;
    request.options.postProcessing.shortcutPath = false;
    const auto compiled = compiler.compile(request);
    if (!compiled) return EXIT_FAILURE;

    const auto volume = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {24.0F, 24.0F, 8.0F}},
        {1.0F, 0.0F, 100'000});
    if (!volume) return EXIT_FAILURE;
    volume.volume->setOccupied(
        {{11.0F, 2.0F, 0.0F}, {13.0F, 20.0F, 8.0F}}, true);

    constexpr std::size_t compileIterations = 100'000;
    std::size_t compileChecksum{};
    const double compileTime = measureMicroseconds([&] {
        for (std::size_t iteration = 0; iteration < compileIterations;
             ++iteration) {
            const auto pipeline = compiler.compile(request);
            compileChecksum += pipeline && pipeline.pipeline->algorithm() ==
                                               SearchAlgorithm::aStar;
        }
    });

    constexpr std::size_t queryIterations = 100;
    const Vec3 start{0.5F, 12.5F, 4.5F};
    const Vec3 goal{23.5F, 12.5F, 4.5F};
    NavigationVolumePathfinder direct;
    std::size_t directChecksum{};
    const double directTime = measureMicroseconds([&] {
        for (std::size_t iteration = 0; iteration < queryIterations;
             ++iteration) {
            const PathResult result = direct.find(
                *volume.volume, start, goal, request.options);
            directChecksum += result.path.points.size() +
                              result.path.expandedNodes;
        }
    });
    std::size_t compiledChecksum{};
    const double compiledTime = measureMicroseconds([&] {
        for (std::size_t iteration = 0; iteration < queryIterations;
             ++iteration) {
            const PathResult result = compiled.pipeline->execute(
                *volume.volume, start, goal);
            compiledChecksum += result.path.points.size() +
                                result.path.expandedNodes;
        }
    });

    std::cout << "compile_iterations=" << compileIterations << '\n'
              << "compile_total_us=" << compileTime << '\n'
              << "compile_average_ns="
              << compileTime * 1'000.0 /
                     static_cast<double>(compileIterations)
              << '\n'
              << "query_iterations=" << queryIterations << '\n'
              << "direct_total_us=" << directTime << '\n'
              << "compiled_total_us=" << compiledTime << '\n'
              << "direct_average_us="
              << directTime / static_cast<double>(queryIterations) << '\n'
              << "compiled_average_us="
              << compiledTime / static_cast<double>(queryIterations) << '\n'
              << "compile_checksum=" << compileChecksum << '\n'
              << "direct_checksum=" << directChecksum << '\n'
              << "compiled_checksum=" << compiledChecksum << '\n';

    return compileChecksum == compileIterations &&
                   directChecksum == compiledChecksum &&
                   directChecksum != 0
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}
