#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <ratio>
#include <utility>
#include <vector>

namespace {

std::vector<beyond_the_stars::Triangle> makeGeometry() {
    using beyond_the_stars::Triangle;
    using beyond_the_stars::Vec3;
    std::vector<Triangle> triangles;
    triangles.reserve(250'000U);
    for (int y = 0; y < 250; ++y) {
        for (int x = 0; x < 500; ++x) {
            const Vec3 a{static_cast<float>(x), static_cast<float>(y), 0.0F};
            const Vec3 b{static_cast<float>(x + 1), static_cast<float>(y), 0.0F};
            const Vec3 c{static_cast<float>(x + 1), static_cast<float>(y + 1), 0.0F};
            const Vec3 d{static_cast<float>(x), static_cast<float>(y + 1), 0.0F};
            triangles.push_back({a, b, c});
            triangles.push_back({a, c, d});
        }
    }
    return triangles;
}

double milliseconds(std::chrono::steady_clock::time_point started) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
        .count();
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    using Clock = std::chrono::steady_clock;
    auto triangles = makeGeometry();
    TriangleSoup geometry(triangles);
    const Aabb bounds{{0.0F, 0.0F, -1.0F}, {500.0F, 250.0F, 2.0F}};

    GroundBuildSettings build;
    build.cellSize = 0.5F;
    build.cellHeight = 0.2F;
    build.agentRadius = 0.25F;
    build.minimumRegionSize = 1;
    build.mergedRegionSize = 4;
    build.regionPartitioning = GroundRegionPartitioning::monotone;
    build.maximumGeneratedLinks = 0;
    build.maximumTriangles = triangles.size();

    GroundStreamingSettings settings;
    settings.tileSize = 32.0F;
    settings.tileBorder = 2.0F;
    settings.coarseCellScale = 2.0F;
    settings.maximumTiles = 256;
    settings.maximumInputTriangles = triangles.size();
    settings.maximumTriangleReferences = triangles.size() * 2U;

    GroundNavigationStream stream;
    const auto coldStarted = Clock::now();
    const GroundStreamingUpdate cold = stream.synchronize(geometry, bounds, build, settings);
    const double coldMilliseconds = milliseconds(coldStarted);
    if (!cold) {
        std::cerr << "cold synchronization failed: " << cold.message << '\n';
        return EXIT_FAILURE;
    }

    const auto refinementStarted = Clock::now();
    stream.waitForRefinement();
    const double refinementMilliseconds = milliseconds(refinementStarted);

    const auto warmStarted = Clock::now();
    const GroundStreamingUpdate warm = stream.synchronize(geometry, bounds, build, settings);
    const double warmMilliseconds = milliseconds(warmStarted);
    if (!warm || warm.rebuiltTileCount != 0) {
        std::cerr << "warm synchronization rebuilt " << warm.rebuiltTileCount << " tiles\n";
        return EXIT_FAILURE;
    }

    triangles.front().a.z = 0.05F;
    TriangleSoup changed(std::move(triangles));
    const auto dirtyStarted = Clock::now();
    const GroundStreamingUpdate dirty = stream.synchronize(changed, bounds, build, settings);
    const double dirtyMilliseconds = milliseconds(dirtyStarted);
    if (!dirty || dirty.rebuiltTileCount == 0 || dirty.rebuiltTileCount >= dirty.activeTileCount) {
        std::cerr << "dirty synchronization rebuilt " << dirty.rebuiltTileCount << " of "
                  << dirty.activeTileCount << " tiles\n";
        return EXIT_FAILURE;
    }
    stream.waitForRefinement();

    const auto queryStarted = Clock::now();
    const PathResult path = stream.findPath({2.0F, 2.0F, 0.0F}, {498.0F, 248.0F, 0.0F});
    const double queryMilliseconds = milliseconds(queryStarted);
    if (!path) {
        std::cerr << "stream query failed: " << path.message << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "triangles=" << cold.inputTriangleCount << '\n'
              << "tiles=" << cold.activeTileCount << '\n'
              << "cold_publish_ms=" << coldMilliseconds << '\n'
              << "cold_partition_ms=" << static_cast<double>(cold.partitionNanoseconds) / 1.0e6
              << '\n'
              << "cold_coarse_build_ms=" << static_cast<double>(cold.coarseBuildNanoseconds) / 1.0e6
              << '\n'
              << "cold_graph_publication_ms="
              << static_cast<double>(cold.publicationNanoseconds) / 1.0e6 << '\n'
              << "refinement_ms=" << refinementMilliseconds << '\n'
              << "warm_sync_ms=" << warmMilliseconds << '\n'
              << "warm_rebuilt_tiles=" << warm.rebuiltTileCount << '\n'
              << "dirty_sync_ms=" << dirtyMilliseconds << '\n'
              << "dirty_rebuilt_tiles=" << dirty.rebuiltTileCount << '\n'
              << "query_ms=" << queryMilliseconds << '\n'
              << "path_points=" << path.path.points.size() << '\n';
    return EXIT_SUCCESS;
}
