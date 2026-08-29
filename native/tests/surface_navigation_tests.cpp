#include <beyond_the_stars/navigation/navigation.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

beyond_the_stars::TriangleSoup makeFloorWallCeiling() {
    using beyond_the_stars::Triangle;
    return beyond_the_stars::TriangleSoup({
        Triangle{{0.0F,0.0F,0.0F},{2.0F,0.0F,0.0F},{2.0F,2.0F,0.0F}},
        Triangle{{0.0F,0.0F,0.0F},{2.0F,2.0F,0.0F},{0.0F,2.0F,0.0F}},
        Triangle{{0.0F,2.0F,0.0F},{2.0F,2.0F,0.0F},{2.0F,2.0F,2.0F}},
        Triangle{{0.0F,2.0F,0.0F},{2.0F,2.0F,2.0F},{0.0F,2.0F,2.0F}},
        Triangle{{0.0F,2.0F,2.0F},{2.0F,2.0F,2.0F},{2.0F,0.0F,2.0F}},
        Triangle{{0.0F,2.0F,2.0F},{2.0F,0.0F,2.0F},{0.0F,0.0F,2.0F}},
    });
}
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    const TriangleSoup geometry = makeFloorWallCeiling();
    auto surface = std::make_shared<SurfaceNavigationProvider>();
    SurfaceBuildSettings settings;
    settings.maximumProjectionDistance = 0.5F;
    const SurfaceBuildResult built = surface->build(geometry, settings);
    ok &= require(built && built.patchCount == 6 && built.edgeCount == 5 &&
                      surface->valid() && surface->domain() ==
                          navigation_domains::surface,
                  "surface provider must build a linked arbitrary-orientation graph");

    const PathResult gravityPath = surface->findPath(
        {0.5F,0.5F,0.2F}, {1.5F,0.5F,1.8F});
    ok &= require(gravityPath && gravityPath.path.points.size() >= 5 &&
                      gravityPath.path.expandedNodes > 0 &&
                      gravityPath.path.volumeRevision == surface->revision(),
                  "surface path must cross floor, wall and ceiling patches");
    ok &= require(distance(gravityPath.path.points.front().position,
                           {0.5F,0.5F,0.0F}) < 0.001F &&
                      distance(gravityPath.path.points.back().position,
                               {1.5F,0.5F,2.0F}) < 0.001F,
                  "surface endpoints must be projected onto their triangles");

    const auto patches = surface->patches();
    ok &= require(patches.size() == 6 && patches[2].normal.y < -0.99F &&
                      patches[4].normal.z < -0.99F,
        "surface patches must preserve wall and ceiling gravity normals");
    const std::array<Vec3, 2> projectionPoints{
        Vec3{0.5F, 0.5F, 0.2F}, Vec3{1.5F, 2.2F, 1.0F}};
    const auto surfaceProjections = surface->projectBatch(projectionPoints);
    ok &= require(
        surfaceProjections.size() == 2 && surfaceProjections[0] &&
            surfaceProjections[1] && surfaceProjections[1]->normal.y < -0.99F,
        "surface projection batches must retain patch position and normal");
    const std::uint64_t initialRevision = surface->revision();
    ok &= require(surface->setPatchEnabled(3, false) &&
                      surface->setPatchEnabled(4, false) &&
                      surface->revision() > initialRevision &&
                      surface->findPath({0.5F,0.5F,0.2F},
                                        {1.5F,0.5F,1.8F}).status ==
                          PathStatus::noPath,
                  "localized surface updates must invalidate blocked gravity routes");
    ok &= require(surface->setPatchEnabled(3, true) &&
                      surface->setPatchEnabled(4, true),
                  "surface patches must be restorable without a full rebuild");

    auto runtimeGeometry = std::make_shared<TriangleSoup>(makeFloorWallCeiling());
    SurfaceNavigationRuntime runtime;
    SurfaceTileDescriptor runtimeTile;
    runtimeTile.id = 1;
    runtimeTile.bounds = {{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 2.0F}};
    runtimeTile.loader = [runtimeGeometry] { return runtimeGeometry; };
    runtimeTile.estimatedBytes = 4'096;
    const auto runtimeInvoker = runtime.addInvoker({1.0F, 1.0F, 1.0F}, 4.0F, 6.0F);
    ok &= require(
        runtime.registerTile(std::move(runtimeTile)) && runtimeInvoker &&
            runtime.update() && runtime.stats().loadedTiles == 1 &&
            runtime.project({0.5F, 0.5F, 0.2F}) &&
            runtime.findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F}) &&
            runtime.rebuildTile(1, *runtimeGeometry) &&
            runtime.stats().rebuildCount == 1,
        "surface runtime must stream, query and atomically rebuild tiles");

    SurfaceNavigationProvider constrained;
    SurfaceBuildSettings constrainedSettings = settings;
    constrainedSettings.maximumNormalAngleDegrees = 45.0F;
    ok &= require(constrained.build(geometry, constrainedSettings) &&
                      constrained.findPath({0.5F,0.5F,0.2F},
                                           {1.5F,0.5F,1.8F}).status ==
                          PathStatus::noPath,
                  "normal-angle constraints must reject impossible gravity changes");
    const TriangleSoup weldedGeometry({
        Triangle{{0.0F,0.0F,0.0F},{1.0F,0.0F,0.0F},{0.0F,1.0F,0.0F}},
        Triangle{{1.00005F,0.0F,0.0F},{1.0F,1.0F,0.0F},
                 {0.0F,1.00005F,0.0F}},
    });
    SurfaceNavigationProvider welded;
    const auto weldedBuild = welded.build(weldedGeometry, settings);
    ok &= require(weldedBuild && weldedBuild.edgeCount == 1 &&
                      welded.findPath({0.2F,0.2F,0.1F},
                                      {0.8F,0.8F,0.1F}),
                  "edge welding must cross spatial-hash cell boundaries");
    SurfaceBuildSettings limited = settings;
    limited.maximumTriangles = 5;
    SurfaceNavigationProvider budgeted;
    ok &= require(budgeted.build(geometry, limited).status ==
                      SurfaceBuildStatus::budgetExceeded,
                  "surface construction must enforce its triangle budget");
    QueryOptions unsupportedRadius;
    unsupportedRadius.traversal.agentRadius = 0.5F;
    ok &= require(surface->findPath({}, {}, unsupportedRadius).status ==
                      PathStatus::invalidRequest,
                  "surface clearance requests must fail until clearance is baked");
    QueryOptions preCancelled;
    preCancelled.execution.cancellationFlag =
        std::make_shared<std::atomic_bool>(true);
    ok &= require(
        surface->findPath(
            {0.5F,0.5F,0.2F}, {1.5F,0.5F,1.8F},
            preCancelled).status == PathStatus::cancelled,
        "surface queries must honor cooperative cancellation");
    QueryOptions expired;
    expired.execution.deadline = std::chrono::steady_clock::now() -
                                 std::chrono::milliseconds(1);
    ok &= require(
        surface->findPath(
            {0.5F,0.5F,0.2F}, {1.5F,0.5F,1.8F},
            expired).status == PathStatus::timedOut,
        "surface queries must honor caller deadlines");

    const auto volume = Volume::empty(
        {{3.0F,-4.0F,-4.0F},{11.0F,4.0F,4.0F}}, {1.0F,0.0F,4'096});
    ok &= require(static_cast<bool>(volume),
                  "surface-to-volume fixture must build its Navigation domain");
    if (volume) {
        MultiDomainPlanner planner;
        const auto surfaceId = planner.registerProvider(surface);
        const auto volumeId = planner.registerProvider(
            std::make_shared<VolumeNavigationProvider>(volume.volume));
        NavDomainTransition gravityTransition;
        if (surfaceId && volumeId) {
            gravityTransition.fromProvider = *surfaceId;
            gravityTransition.toProvider = *volumeId;
        }
        gravityTransition.entry = {1.5F,0.5F,2.0F};
        gravityTransition.exit = {3.5F,0.5F,2.0F};
        gravityTransition.action =
            NavAction::fromName("test.change-gravity");
        gravityTransition.traversalCost = 2.0F;
        const auto transition = planner.addTransition(gravityTransition);
        const auto combined = planner.findPath(
            {0.5F,0.5F,0.2F}, {10.5F,0.5F,2.0F});
        ok &= require(surfaceId && volumeId && transition && combined &&
                          combined.segments.size() == 2 &&
                          combined.segments.front().domain ==
                              navigation_domains::surface &&
                          combined.segments.back().domain ==
                              navigation_domains::volume &&
                          combined.transitions.size() == 1 &&
                          combined.transitions.front().action ==
                              NavAction::fromName("test.change-gravity"),
                      "surface paths must compose with Navigation through the unified graph");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
