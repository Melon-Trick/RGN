#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <ratio>
#include <utility>
#include <vector>

namespace {

beyond_the_stars::TriangleSoup makeSlalom(int side) {
    using beyond_the_stars::Triangle;
    using beyond_the_stars::Vec3;
    std::vector<Triangle> triangles;
    triangles.reserve(static_cast<std::size_t>(side) * static_cast<std::size_t>(side) * 2U);
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
            const bool verticalWall = x > 0 && x + 1 < side && x % 12 == 0;
            const bool upperOpening = (x / 12) % 2 == 0 && y >= side - 8;
            const bool lowerOpening = (x / 12) % 2 != 0 && y < 8;
            if (verticalWall && !upperOpening && !lowerOpening)
                continue;
            const Vec3 a{static_cast<float>(x), static_cast<float>(y), 0.0F};
            const Vec3 b{static_cast<float>(x + 1), static_cast<float>(y), 0.0F};
            const Vec3 c{static_cast<float>(x + 1), static_cast<float>(y + 1), 0.0F};
            const Vec3 d{static_cast<float>(x), static_cast<float>(y + 1), 0.0F};
            triangles.push_back({a, b, c});
            triangles.push_back({a, c, d});
        }
    }
    return beyond_the_stars::TriangleSoup(std::move(triangles));
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;

    constexpr int side = 64;
    constexpr std::size_t queryCount = 100;
    const TriangleSoup geometry = makeSlalom(side);
    GroundBuildSettings settings;
    settings.cellSize = 0.25F;
    settings.cellHeight = 0.1F;
    settings.agentHeight = 1.8F;
    settings.agentRadius = 0.35F;
    settings.minimumRegionSize = 4;
    settings.mergedRegionSize = 12;
    settings.maximumPathPolygons = 8'192;
    settings.maximumStraightPathPoints = 4'096;
    settings.maximumJumpRise = 1.25F;
    settings.maximumJumpDistance = 2.0F;
    settings.maximumFallDistance = 3.0F;
    settings.maximumGeneratedLinks = 8'192;
    GroundNavigationProvider provider;

    const auto buildStart = Clock::now();
    const GroundBuildResult built = provider.build(
        geometry,
        {{0.0F, 0.0F, -1.0F}, {static_cast<float>(side), static_cast<float>(side), 2.0F}},
        settings);
    const double buildMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - buildStart).count();
    if (!built)
        return EXIT_FAILURE;

    QueryOptions options;
    options.traversal.agentRadius = settings.agentRadius;
    options.traversal.preferredClearance = 1.0F;
    options.trajectory.maximumSpeed = 4.3F;
    options.trajectory.maximumLateralAcceleration = 8.0F;
    const Vec3 start{2.0F, 2.0F, 0.0F};
    const Vec3 goal{static_cast<float>(side) - 2.0F, static_cast<float>(side) - 2.0F, 0.0F};
    std::size_t succeeded{};
    std::uint64_t checksum{};
    const auto queryStart = Clock::now();
    for (std::size_t iteration = 0; iteration < queryCount; ++iteration) {
        const PathResult result = provider.findPath(start, goal, options);
        if (!result)
            continue;
        ++succeeded;
        checksum += result.path.points.size() + result.path.corridor.size();
        checksum += static_cast<std::uint64_t>(std::llround(result.path.length * 1'000.0F));
        checksum +=
            static_cast<std::uint64_t>(std::llround(result.path.minimumClearance * 1'000.0F));
    }
    const double queryMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - queryStart).count();

    std::cout << "ground_polygons=" << built.field.polygonCount << '\n'
              << "ground_generated_links=" << built.field.generatedLinkCount << '\n'
              << "ground_build_ms=" << buildMilliseconds << '\n'
              << "queries=" << queryCount << '\n'
              << "queries_succeeded=" << succeeded << '\n'
              << "query_total_ms=" << queryMilliseconds << '\n'
              << "query_average_us="
              << queryMilliseconds * 1'000.0 / static_cast<double>(queryCount) << '\n'
              << "checksum=" << checksum << '\n';
    return succeeded == queryCount ? EXIT_SUCCESS : EXIT_FAILURE;
}
