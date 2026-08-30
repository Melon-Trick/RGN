#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <utility>
#include <vector>

namespace {

beyond_the_stars::TriangleSoup makeGrid(int side) {
    using beyond_the_stars::Triangle;
    using beyond_the_stars::Vec3;
    std::vector<Triangle> triangles;
    triangles.reserve(
        static_cast<std::size_t>(side) * static_cast<std::size_t>(side) * 2U);
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
            const Vec3 lowerLeft{
                static_cast<float>(x), static_cast<float>(y), 0.0F};
            const Vec3 lowerRight{
                static_cast<float>(x + 1), static_cast<float>(y), 0.0F};
            const Vec3 upperRight{
                static_cast<float>(x + 1), static_cast<float>(y + 1), 0.0F};
            const Vec3 upperLeft{
                static_cast<float>(x), static_cast<float>(y + 1), 0.0F};
            triangles.push_back({lowerLeft, lowerRight, upperRight});
            triangles.push_back({lowerLeft, upperRight, upperLeft});
        }
    }
    return beyond_the_stars::TriangleSoup(std::move(triangles));
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;

    constexpr int gridSide = 64;
    constexpr std::size_t queryCount = 50;
    const TriangleSoup geometry = makeGrid(gridSide);
    SurfaceNavigationProvider provider;
    SurfaceBuildSettings settings;
    settings.maximumProjectionDistance = 0.5F;

    const auto buildStarted = Clock::now();
    const SurfaceBuildResult built = provider.build(geometry, settings);
    const double buildMilliseconds =
        std::chrono::duration<double, std::milli>(
            Clock::now() - buildStarted).count();
    if (!built) return EXIT_FAILURE;

    QueryOptions options;
    options.search.maximumExpandedNodes = 100'000;
    const Vec3 start{0.25F, 0.25F, 0.2F};
    const Vec3 goal{
        static_cast<float>(gridSide) - 0.25F,
        static_cast<float>(gridSide) - 0.25F, 0.2F};
    std::size_t succeeded{};
    std::uint64_t checksum{};
    const auto queriesStarted = Clock::now();
    for (std::size_t iteration = 0; iteration < queryCount; ++iteration) {
        const PathResult path = provider.findPath(start, goal, options);
        if (path) {
            ++succeeded;
            checksum += path.path.expandedNodes;
            checksum += path.path.points.size();
        }
    }
    const double queryMilliseconds =
        std::chrono::duration<double, std::milli>(
            Clock::now() - queriesStarted).count();

    std::cout
        << "surface_patches=" << built.patchCount << '\n'
        << "surface_edges=" << built.edgeCount << '\n'
        << "build_ms=" << buildMilliseconds << '\n'
        << "queries=" << queryCount << '\n'
        << "queries_succeeded=" << succeeded << '\n'
        << "query_total_ms=" << queryMilliseconds << '\n'
        << "query_average_us="
        << queryMilliseconds * 1'000.0 /
               static_cast<double>(queryCount) << '\n'
        << "checksum=" << checksum << '\n';
    return succeeded == queryCount ? EXIT_SUCCESS : EXIT_FAILURE;
}
