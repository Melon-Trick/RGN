#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <utility>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

void appendQuad(std::vector<beyond_the_stars::Triangle>& triangles,
                float minimumX,
                float minimumY,
                float height = 0.0F) {
    using beyond_the_stars::Triangle;
    triangles.push_back({{minimumX, minimumY, height},
                         {minimumX + 1.0F, minimumY + 1.0F, height},
                         {minimumX, minimumY + 1.0F, height}});
    triangles.push_back({{minimumX, minimumY, height},
                         {minimumX + 1.0F, minimumY, height},
                         {minimumX + 1.0F, minimumY + 1.0F, height}});
}

std::vector<beyond_the_stars::Triangle> floorGeometry() {
    std::vector<beyond_the_stars::Triangle> triangles;
    triangles.reserve(std::size_t{32} * 32U * 2U);
    for (int x = 0; x < 32; ++x) {
        for (int y = 0; y < 32; ++y)
            appendQuad(triangles, static_cast<float>(x), static_cast<float>(y));
    }
    return triangles;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    auto triangles = floorGeometry();
    TriangleSoup geometry(triangles);

    GroundBuildSettings build;
    build.cellSize = 0.25F;
    build.cellHeight = 0.2F;
    build.agentRadius = 0.25F;
    build.minimumRegionSize = 1;
    build.mergedRegionSize = 4;
    build.maximumGeneratedLinks = 0;

    GroundStreamingSettings streaming;
    streaming.tileSize = 8.0F;
    streaming.tileBorder = 1.0F;
    streaming.coarseCellScale = 1.0F;
    streaming.maximumTiles = 64;
    streaming.asynchronousRefinement = false;

    GroundNavigationStream stream;
    const Aabb bounds{{0.0F, 0.0F, -1.0F}, {32.0F, 32.0F, 2.0F}};
    const GroundStreamingUpdate cold = stream.synchronize(geometry, bounds, build, streaming);
    if (!cold)
        std::cerr << "stream sync status=" << static_cast<int>(cold.status)
                  << " message=" << cold.message << " tiles=" << cold.activeTileCount
                  << " rebuilt=" << cold.rebuiltTileCount << '\n';
    ok &= require(cold && stream.valid() && cold.activeTileCount > 1
                      && cold.rebuiltTileCount == cold.activeTileCount,
                  "cold synchronization must publish independently queryable Ground tiles");

    const PathResult path = stream.findPath({1.0F, 1.0F, 0.0F}, {31.0F, 31.0F, 0.0F});
    if (!path)
        std::cerr << "stream path status=" << static_cast<int>(path.status)
                  << " message=" << path.message << '\n';
    ok &= require(path && path.path.points.size() >= 2,
                  "the native portal graph must route across Ground tile boundaries");
    const GroundDebugSnapshot pathDebug = stream.debugSnapshot();
    const auto markedCorridor = static_cast<std::size_t>(std::ranges::count_if(
        pathDebug.polygons, [](const GroundDebugPolygon& polygon) { return polygon.corridor; }));
    ok &= require(pathDebug.queryState == GroundDebugQueryState::success && markedCorridor > 0
                      && markedCorridor == pathDebug.corridorPolygonCount,
                  "stream diagnostics must reconstruct the outer route corridor only");
    const Vec3 failedStart{-20.0F, -20.0F, 0.0F};
    const Vec3 failedGoal{60.0F, 60.0F, 0.0F};
    const PathResult failed = stream.findPath(failedStart, failedGoal);
    const GroundDebugSnapshot failedDebug = stream.debugSnapshot();
    bool containsStaleTileTrace{};
    for (const GroundDebugPolygon& polygon : failedDebug.polygons)
        containsStaleTileTrace = containsStaleTileTrace || polygon.explored || polygon.corridor
                                 || polygon.start || polygon.goal || polygon.frontier;
    for (const GroundDebugLink& link : failedDebug.links)
        containsStaleTileTrace = containsStaleTileTrace || link.corridor;
    ok &= require(!failed && failedDebug.queryState == GroundDebugQueryState::corridorFailed
                      && failedDebug.queryStart == failedStart
                      && failedDebug.queryGoal == failedGoal && !containsStaleTileTrace,
                  "stream diagnostics must describe the outer query instead of an arbitrary tile");

    const GroundStreamingUpdate warm = stream.synchronize(geometry, bounds, build, streaming);
    ok &= require(warm && warm.rebuiltTileCount == 0
                      && warm.unchangedTileCount == cold.activeTileCount,
                  "an identical snapshot must reuse every native tile");

    triangles.front().a.z = 0.05F;
    TriangleSoup changed(std::move(triangles));
    const GroundStreamingUpdate dirty = stream.synchronize(changed, bounds, build, streaming);
    ok &= require(dirty && dirty.rebuiltTileCount > 0
                      && dirty.rebuiltTileCount < dirty.activeTileCount,
                  "a local geometry edit must rebuild only affected tiles and borders");
    ok &= require(stream.debugSnapshot().tiles.size() == dirty.activeTileCount,
                  "the combined debug snapshot must preserve native streaming tile identity");

    std::vector<Triangle> sparseTriangles;
    for (int x = 0; x < 4; ++x) {
        for (int y = 0; y < 4; ++y) {
            appendQuad(sparseTriangles, static_cast<float>(x), static_cast<float>(y));
            appendQuad(sparseTriangles, 1'000.0F + static_cast<float>(x), static_cast<float>(y));
        }
    }
    TriangleSoup sparseGeometry(sparseTriangles);
    GroundStreamingSettings sparseSettings = streaming;
    sparseSettings.maximumTiles = 4;
    sparseSettings.tileBorder = 0.0F;
    GroundNavigationStream sparseStream;
    const GroundStreamingUpdate sparse = sparseStream.synchronize(
        sparseGeometry, {{0.0F, 0.0F, -1.0F}, {1'008.0F, 8.0F, 2.0F}}, build, sparseSettings);
    if (!sparse || sparse.activeTileCount != 2)
        std::cerr << "sparse sync status=" << static_cast<int>(sparse.status)
                  << " message=" << sparse.message << " tiles=" << sparse.activeTileCount << '\n';
    ok &= require(sparse && sparse.activeTileCount == 2,
                  "sparse authoritative ranges must not allocate or reject every empty tile");

    std::vector<Triangle> erodedTriangles;
    for (int x = 0; x < 8; ++x) {
        for (int y = 0; y < 8; ++y)
            appendQuad(erodedTriangles, static_cast<float>(x), static_cast<float>(y));
    }
    appendQuad(erodedTriangles, 16.0F, 0.0F);
    TriangleSoup erodedGeometry(erodedTriangles);
    GroundBuildSettings erodedBuild = build;
    erodedBuild.agentRadius = 0.75F;
    GroundNavigationStream erodedStream;
    const Aabb erodedBounds{{0.0F, 0.0F, -1.0F}, {24.0F, 8.0F, 2.0F}};
    const GroundStreamingUpdate eroded =
        erodedStream.synchronize(erodedGeometry, erodedBounds, erodedBuild, sparseSettings);
    ok &= require(eroded && erodedStream.valid() && eroded.activeTileCount == 1,
                  "an eroded empty edge tile must not reject the navigable streaming snapshot");
    const GroundStreamingUpdate erodedWarm =
        erodedStream.synchronize(erodedGeometry, erodedBounds, erodedBuild, sparseSettings);
    ok &= require(erodedWarm && erodedWarm.rebuiltTileCount == 0
                      && erodedWarm.unchangedTileCount > erodedWarm.activeTileCount,
                  "an eroded empty edge tile must remain cached across identical snapshots");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
