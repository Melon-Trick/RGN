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

beyond_the_stars::TriangleSoup makeTraversalStress(int platformCountPerAxis) {
    using beyond_the_stars::Triangle;
    using beyond_the_stars::Vec3;
    std::vector<Triangle> triangles;
    triangles.reserve(static_cast<std::size_t>(platformCountPerAxis)
                      * static_cast<std::size_t>(platformCountPerAxis) * 2U);
    constexpr float platformSize = 2.0F;
    constexpr float platformStride = 3.0F;
    for (int z = 0; z < platformCountPerAxis; ++z) {
        for (int x = 0; x < platformCountPerAxis; ++x) {
            const float left = static_cast<float>(x) * platformStride;
            const float bottom = static_cast<float>(z) * platformStride;
            const float height = static_cast<float>((x + z) % 2);
            const Vec3 a{left, bottom, height};
            const Vec3 b{left + platformSize, bottom, height};
            const Vec3 c{left + platformSize, bottom + platformSize, height};
            const Vec3 d{left, bottom + platformSize, height};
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

    constexpr int stressPlatformsPerAxis = 16;
    const TriangleSoup stressGeometry = makeTraversalStress(stressPlatformsPerAxis);
    GroundBuildSettings stressSettings = settings;
    stressSettings.cellSize = 0.1F;
    stressSettings.minimumRegionSize = 1;
    stressSettings.mergedRegionSize = 2;
    const float stressExtent = static_cast<float>(stressPlatformsPerAxis) * 3.0F;
    GroundNavigationProvider stressProvider;
    const auto stressStart = Clock::now();
    const GroundBuildResult stressBuild =
        stressProvider.build(stressGeometry,
                             {{-1.0F, -1.0F, -1.0F}, {stressExtent, stressExtent, 3.0F}},
                             stressSettings);
    const double stressBuildMilliseconds =
        std::chrono::duration<double, std::milli>(Clock::now() - stressStart).count();
    if (!stressBuild)
        return EXIT_FAILURE;

    std::cout << "ground_polygons=" << built.field.polygonCount << '\n'
              << "ground_generated_links=" << built.field.generatedLinkCount << '\n'
              << "ground_build_ms=" << buildMilliseconds << '\n'
              << "queries=" << queryCount << '\n'
              << "queries_succeeded=" << succeeded << '\n'
              << "query_total_ms=" << queryMilliseconds << '\n'
              << "query_average_us="
              << queryMilliseconds * 1'000.0 / static_cast<double>(queryCount) << '\n'
              << "traversal_stress_platforms=" << stressPlatformsPerAxis * stressPlatformsPerAxis
              << '\n'
              << "traversal_stress_polygons=" << stressBuild.field.polygonCount << '\n'
              << "traversal_stress_generated_links=" << stressBuild.field.generatedLinkCount << '\n'
              << "traversal_stress_limit_reached="
              << (stressBuild.field.generatedLinkCount >= stressSettings.maximumGeneratedLinks)
              << '\n'
              << "traversal_stress_build_ms=" << stressBuildMilliseconds << '\n'
              << "checksum=" << checksum << '\n';
    return succeeded == queryCount ? EXIT_SUCCESS : EXIT_FAILURE;
}
