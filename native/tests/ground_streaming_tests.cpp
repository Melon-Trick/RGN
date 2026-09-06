#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/navigation/trajectory/motion_plan.h>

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

bool seamMatchesMonolithic(bool rotated, float offset, bool stacked, bool gap) {
    using namespace beyond_the_stars;
    std::vector<Triangle> triangles;
    const int passageCount = gap ? 1 : 3;
    for (int passage = 0; passage < passageCount; ++passage) {
        const float height = stacked ? static_cast<float>(passage * 4) : 0.0F;
        const int begin = stacked ? 2 : passage * 5 + 1;
        for (int x = 0; x < 32; ++x) {
            if (gap && x == 15)
                continue;
            for (int y = begin; y < begin + 3; ++y) {
                appendQuad(triangles,
                           offset + static_cast<float>(rotated ? y : x),
                           offset + static_cast<float>(rotated ? x : y),
                           height);
            }
        }
    }
    TriangleSoup geometry(triangles);
    GroundBuildSettings build;
    build.cellSize = 0.25F;
    build.cellHeight = 0.2F;
    build.agentRadius = 0.25F;
    build.minimumRegionSize = 1;
    build.mergedRegionSize = 4;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings settings;
    settings.tileSize = 16.0F;
    settings.tileBorder = 1.0F;
    settings.coarseCellScale = 1.0F;
    settings.asynchronousRefinement = false;
    const Aabb bounds{
        {offset, offset, -1.0F},
        {offset + (rotated ? 16.0F : 32.0F), offset + (rotated ? 32.0F : 16.0F), 12.0F}};
    GroundNavigationProvider monolithic;
    GroundNavigationStream stream;
    if (!monolithic.build(geometry, bounds, build)
        || !stream.synchronize(geometry, bounds, build, settings))
        return false;
    bool ok = true;
    for (int passage = 0; passage < passageCount; ++passage) {
        const float tangent = stacked ? 3.5F : static_cast<float>(passage * 5) + 2.5F;
        const float height = stacked ? static_cast<float>(passage * 4) : 0.0F;
        const Vec3 start{
            offset + (rotated ? tangent : 2.0F), offset + (rotated ? 2.0F : tangent), height};
        const Vec3 goal{
            offset + (rotated ? tangent : 30.0F), offset + (rotated ? 30.0F : tangent), height};
        for (int reverse = 0; reverse < 2; ++reverse) {
            const auto reference =
                monolithic.findPath(reverse == 0 ? start : goal, reverse == 0 ? goal : start);
            const auto actual =
                stream.findPath(reverse == 0 ? start : goal, reverse == 0 ? goal : start);
            const bool referenceReached = reference.status == PathStatus::success;
            const bool reached = actual.status == PathStatus::success;
            const bool matches = referenceReached == !gap && reached == referenceReached;
            if (!matches)
                std::cerr << "Seam mismatch passage=" << passage << " rotated=" << rotated
                          << " stacked=" << stacked << " gap=" << gap << " reverse=" << reverse
                          << " reference=" << static_cast<int>(reference.status)
                          << " streamed=" << static_cast<int>(actual.status) << '\n';
            ok &= matches;
            if (reached) {
                MultiDomainPathResult route;
                route.query = actual;
                route.segments = {
                    {1, navigation_domains::ground, 0, actual.path.points.size() - 1}};
                const auto motion =
                    MotionPlan::buildRoute(route, build.agentRadius, build.agentHeight);
                const bool continuous = motion.segmentCount() == 1
                                        && motion.status() == MotionPlanStatus::certifiedGround;
                if (!continuous)
                    std::cerr << "Motion seam mismatch passage=" << passage
                              << " rotated=" << rotated << " stacked=" << stacked
                              << " reverse=" << reverse
                              << " snapshots=" << actual.path.topology.size()
                              << " segments=" << motion.segmentCount()
                              << " status=" << static_cast<int>(motion.status()) << '\n';
                ok &=
                    require(continuous, "real tiled corridors must remain continuously executable");
            }
        }
        for (int other = 0; other < passageCount; ++other) {
            if (other == passage)
                continue;
            Vec3 disconnectedGoal = goal;
            if (stacked) {
                disconnectedGoal.z = static_cast<float>(other * 4);
            } else {
                auto& coordinate = rotated ? disconnectedGoal.x : disconnectedGoal.y;
                coordinate = offset + static_cast<float>(other * 5) + 2.5F;
            }
            ok &= require(monolithic.findPath(start, disconnectedGoal).status != PathStatus::success
                              && stream.findPath(start, disconnectedGoal).status
                                     != PathStatus::success,
                          "a seam must not connect independent passages or stacked floors");
        }
    }
    return ok;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    ok &= require(seamMatchesMonolithic(false, 0.0F, false, false),
                  "X seam must retain all passages");
    ok &= require(seamMatchesMonolithic(true, -32.0F, false, false),
                  "Y seam must retain all passages at negative coordinates");
    ok &= require(seamMatchesMonolithic(false, 0.0F, true, false),
                  "Seam must retain every stacked floor");
    ok &= require(seamMatchesMonolithic(false, 0.0F, false, true),
                  "Seam must not bridge absent walkable geometry");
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
    ok &= require(path.path.topology.size() > 1,
                  "streamed routes must retain independent provider-local corridor snapshots");
    for (const auto& span : path.path.topology)
        ok &= require(span.geometry.valid() && span.firstPathPoint <= span.lastPathPoint
                          && span.lastPathPoint < path.path.points.size(),
                      "suppressed debug traces must not suppress executable corridor evidence");
    const auto offsetRoute = stream.findPath({1.0F, 2.0F, 0.0F}, {31.0F, 2.0F, 0.0F});
    ok &= require(offsetRoute && offsetRoute.path.length <= 30.01F,
                  "continuous seams must not force a flat offset route through tile midpoints");
    // Restore the query used by the debug assertions below.
    static_cast<void>(stream.findPath({1.0F, 1.0F, 0.0F}, {31.0F, 31.0F, 0.0F}));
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
                      && warm.unchangedTileCount == cold.activeTileCount
                      && warm.revision == cold.revision && warm.publicationNanoseconds == 0,
                  "an identical snapshot must reuse every native tile");
    const PathResult warmPath = stream.findPath({1.0F, 1.0F, 0.0F}, {31.0F, 31.0F, 0.0F});
    ok &= require(warmPath
                      && std::ranges::equal(path.path.points,
                                            warmPath.path.points,
                                            [](const auto& first, const auto& second) {
                                                return first.position == second.position;
                                            }),
                  "an unchanged snapshot must preserve the executable path");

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
