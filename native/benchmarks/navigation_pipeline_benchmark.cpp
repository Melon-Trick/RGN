#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <ratio>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

bool executable(const beyond_the_stars::Path& path,
                const beyond_the_stars::Volume& volume,
                float radius = 0) {
    const beyond_the_stars::VolumeTrajectoryConstraint constraint(volume);
    if (path.points.empty())
        return false;
    for (std::size_t i = 1; i < path.points.size(); ++i)
        if (!constraint.permitsSegment(
                path.points[i - 1].position, path.points[i].position, radius))
            return false;
    return true;
}

template <typename Operation>
double meanMicroseconds(std::size_t iterations, Operation&& operation) {
    const auto begin = Clock::now();
    for (std::size_t iteration = 0; iteration < iterations; ++iteration)
        operation();
    const auto elapsed = std::chrono::duration<double, std::micro>(Clock::now() - begin).count();
    return elapsed / static_cast<double>(iterations);
}

beyond_the_stars::BuildResult buildZigzagWorld() {
    using namespace beyond_the_stars;
    auto result = Volume::empty({{0.0F, 0.0F, 0.0F}, {32.0F, 32.0F, 32.0F}}, {1.0F, 0.0F, 40'000});
    if (!result)
        return result;
    static_cast<void>(
        result.volume->setOccupied({{8.001F, 0.001F, 0.001F}, {8.999F, 23.999F, 31.999F}}, true));
    static_cast<void>(
        result.volume->setOccupied({{16.001F, 8.001F, 0.001F}, {16.999F, 31.999F, 31.999F}}, true));
    static_cast<void>(
        result.volume->setOccupied({{24.001F, 0.001F, 0.001F}, {24.999F, 23.999F, 31.999F}}, true));
    return result;
}

beyond_the_stars::BuildResult buildClearanceWorld() {
    using namespace beyond_the_stars;
    auto result = Volume::empty({{0.0F, 0.0F, 0.0F}, {16.0F, 16.0F, 16.0F}}, {1.0F, 0.0F, 40'000});
    if (!result)
        return result;
    static_cast<void>(
        result.volume->setOccupied({{8.001F, 0.001F, 0.001F}, {8.999F, 1.999F, 15.999F}}, true));
    static_cast<void>(
        result.volume->setOccupied({{8.001F, 6.001F, 0.001F}, {8.999F, 7.999F, 15.999F}}, true));
    static_cast<void>(
        result.volume->setOccupied({{8.001F, 9.001F, 0.001F}, {8.999F, 15.999F, 15.999F}}, true));
    return result;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    const auto zigzag = buildZigzagWorld();
    const auto clearance = buildClearanceWorld();
    if (!zigzag || !clearance)
        return EXIT_FAILURE;

    QueryOptions rawOptions;
    rawOptions.search.algorithm = SearchAlgorithm::aStar;
    rawOptions.search.connectivity = 6;
    rawOptions.postProcessing.shortcutPath = false;
    rawOptions.hierarchy.enabled = false;
    rawOptions.search.maximumExpandedNodes = 100'000;

    QueryOptions processedOptions = rawOptions;
    processedOptions.postProcessing.shortcutPath = true;
    processedOptions.postProcessing.smoothingSubdivisions = 8;
    processedOptions.trajectory.maximumSpeed = 8.0F;
    processedOptions.trajectory.maximumLateralAcceleration = 3.0F;

    const Vec3 zigzagStart{1.5F, 3.5F, 16.5F};
    const Vec3 zigzagGoal{30.5F, 28.5F, 16.5F};
    const PathResult raw =
        NavigationPlanner::findPath(*zigzag.volume, zigzagStart, zigzagGoal, rawOptions);
    const PathResult processed =
        NavigationPlanner::findPath(*zigzag.volume, zigzagStart, zigzagGoal, processedOptions);

    constexpr std::size_t pathIterations = 12;
    std::size_t checksum{};
    const double rawLatency = meanMicroseconds(pathIterations, [&] {
        const auto result =
            NavigationPlanner::findPath(*zigzag.volume, zigzagStart, zigzagGoal, rawOptions);
        checksum += result.path.points.size();
    });
    const double processedLatency = meanMicroseconds(pathIterations, [&] {
        const auto result =
            NavigationPlanner::findPath(*zigzag.volume, zigzagStart, zigzagGoal, processedOptions);
        checksum += result.path.corridor.size();
    });

    QueryOptions shortestOptions = rawOptions;
    shortestOptions.postProcessing.shortcutPath = true;
    const PathResult shortest = NavigationPlanner::findPath(
        *clearance.volume, {1.5F, 8.5F, 8.5F}, {14.5F, 8.5F, 8.5F}, shortestOptions);
    QueryOptions largeAgentOptions = processedOptions;
    largeAgentOptions.traversal.agentRadius = 0.75F;
    largeAgentOptions.traversal.preferredClearance = 2.0F;
    largeAgentOptions.traversal.clearanceWeight = 20.0F;
    const PathResult largeAgent = NavigationPlanner::findPath(
        *clearance.volume, {1.5F, 8.5F, 8.5F}, {14.5F, 8.5F, 8.5F}, largeAgentOptions);

    const auto shortDynamicWorld =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {0.5F, 0.0F, 16'384});
    if (!shortDynamicWorld)
        return EXIT_FAILURE;
    Path shortRoute;
    shortRoute.points = {
        {{-3.5F, -2.0F, 0.0F}, shortDynamicWorld.volume->id()},
        {{-1.0F, -2.0F, 0.0F}, shortDynamicWorld.volume->id()},
        {{1.0F, -2.0F, 0.0F}, shortDynamicWorld.volume->id()},
        {{3.0F, -2.0F, 0.0F}, shortDynamicWorld.volume->id()},
        {{3.0F, 2.0F, 0.0F}, shortDynamicWorld.volume->id()},
    };
    NavigationDynamicOcclusion shortObstruction(shortDynamicWorld.volume);
    std::vector<Int3> shortWall;
    for (std::int32_t z = 6; z <= 9; ++z)
        for (std::int32_t y = 2; y <= 6; ++y)
            for (std::int32_t x = 7; x <= 8; ++x)
                shortWall.push_back({x, y, z});
    if (!shortObstruction.update(shortWall))
        return EXIT_FAILURE;

    NavigationDynamicReplanner replanner;
    QueryOptions replanOptions;
    replanOptions.search.maximumExpandedNodes = 50'000;
    const auto shortRepair = replanner.repair(*shortDynamicWorld.volume,
                                              shortRoute,
                                              shortRoute.points.front().position,
                                              shortRoute.points.back().position,
                                              replanOptions);
    const auto shortFull = NavigationPlanner::findPath(*shortDynamicWorld.volume,
                                                       shortRoute.points.front().position,
                                                       shortRoute.points.back().position,
                                                       replanOptions);

    const auto dynamicWorld = buildZigzagWorld();
    if (!dynamicWorld)
        return EXIT_FAILURE;
    QueryOptions longReplanOptions = rawOptions;
    const PathResult originalRoute = NavigationPlanner::findPath(
        *dynamicWorld.volume, zigzagStart, zigzagGoal, longReplanOptions);
    if (!originalRoute || originalRoute.path.points.size() < 12)
        return EXIT_FAILURE;
    const Path& route = originalRoute.path;
    NavigationDynamicOcclusion obstruction(dynamicWorld.volume);
    const Int3 blockedPoint = route.points[5].voxel;
    if (!obstruction.update({blockedPoint}))
        return EXIT_FAILURE;

    const NavigationReplanResult repaired = replanner.repair(*dynamicWorld.volume,
                                                             route,
                                                             route.points.front().position,
                                                             route.points.back().position,
                                                             longReplanOptions);
    const PathResult fullyReplanned = NavigationPlanner::findPath(*dynamicWorld.volume,
                                                                  route.points.front().position,
                                                                  route.points.back().position,
                                                                  longReplanOptions);
    constexpr std::size_t replanIterations = 12;
    const double repairLatency = meanMicroseconds(replanIterations, [&] {
        const auto result = replanner.repair(*dynamicWorld.volume,
                                             route,
                                             route.points.front().position,
                                             route.points.back().position,
                                             longReplanOptions);
        checksum += result.query.path.points.size();
    });
    const double fullReplanLatency = meanMicroseconds(replanIterations, [&] {
        const auto result = NavigationPlanner::findPath(*dynamicWorld.volume,
                                                        route.points.front().position,
                                                        route.points.back().position,
                                                        longReplanOptions);
        checksum += result.path.points.size();
    });

    const bool valid =
        raw && processed && shortest && largeAgent && shortRepair && shortFull && repaired
        && fullyReplanned && processed.path.points.size() < raw.path.points.size()
        && processed.path.length <= raw.path.length + 0.01F && !processed.path.corridor.empty()
        && NavigationPathPostProcessor::validate(processed.path, *zigzag.volume, processedOptions)
        && executable(processed.path, *zigzag.volume)
        && executable(shortest.path, *clearance.volume)
        && executable(largeAgent.path, *clearance.volume, largeAgentOptions.traversal.agentRadius)
        && executable(shortRepair.query.path, *shortDynamicWorld.volume)
        && executable(shortFull.path, *shortDynamicWorld.volume)
        && executable(repaired.query.path, *dynamicWorld.volume)
        && executable(fullyReplanned.path, *dynamicWorld.volume)
        && largeAgent.path.minimumClearance > shortest.path.minimumClearance
        && shortRepair.level == NavigationReplanLevel::partialReplan
        // Keep each algorithm below its reviewed historical work (165 / 513 nodes).
        // A cheaper full query must not turn a faster local repair into a failure: the
        // rejoin target and the final goal have different visibility around this obstacle.
        && shortRepair.searchedNodes <= 165 && shortFull.path.expandedNodes <= 513
        && repaired.level == NavigationReplanLevel::partialReplan && repaired.reusedPathPoints > 0
        && repaired.searchedNodes < fullyReplanned.path.expandedNodes && checksum != 0;

    std::cout << std::fixed << std::setprecision(2) << "raw_points=" << raw.path.points.size()
              << '\n'
              << "processed_points=" << processed.path.points.size() << '\n'
              << "raw_length=" << raw.path.length << '\n'
              << "processed_length=" << processed.path.length << '\n'
              << "corridor_samples=" << processed.path.corridor.size() << '\n'
              << "accepted_shortcuts=" << processed.path.postProcess.acceptedShortcuts << '\n'
              << "accepted_smooth_segments=" << processed.path.postProcess.acceptedSmoothSegments
              << '\n'
              << "raw_query_us=" << rawLatency << '\n'
              << "processed_query_us=" << processedLatency << '\n'
              << "shortest_clearance=" << shortest.path.minimumClearance << '\n'
              << "large_agent_clearance=" << largeAgent.path.minimumClearance << '\n'
              << "short_repair_nodes=" << shortRepair.searchedNodes << '\n'
              << "short_full_replan_nodes=" << shortFull.path.expandedNodes << '\n'
              << "repair_us=" << repairLatency << '\n'
              << "full_replan_us=" << fullReplanLatency << '\n'
              << "repair_nodes=" << repaired.searchedNodes << '\n'
              << "full_replan_nodes=" << fullyReplanned.path.expandedNodes << '\n'
              << "reused_path_points=" << repaired.reusedPathPoints << '\n'
              << "validated_segments=" << repaired.validatedSegments << '\n';
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
