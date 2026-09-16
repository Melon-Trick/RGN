#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

beyond_the_stars::TriangleSoup makeFloorWallCeiling() {
    using beyond_the_stars::Triangle;
    return beyond_the_stars::TriangleSoup({
        Triangle{{0.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 0.0F}},
        Triangle{{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 0.0F}, {0.0F, 2.0F, 0.0F}},
        Triangle{{0.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 0.0F}, {2.0F, 2.0F, 2.0F}, {0.0F, 2.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 2.0F}, {2.0F, 2.0F, 2.0F}, {2.0F, 0.0F, 2.0F}},
        Triangle{{0.0F, 2.0F, 2.0F}, {2.0F, 0.0F, 2.0F}, {0.0F, 0.0F, 2.0F}},
    });
}

bool surfaceScratchAdmission() {
    using namespace beyond_the_stars;
    std::vector<Triangle> triangles;
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            const Vec3 a{static_cast<float>(x), static_cast<float>(y), 0};
            const Vec3 b = a + Vec3{1, 0, 0};
            const Vec3 c = a + Vec3{1, 1, 0};
            const Vec3 d = a + Vec3{0, 1, 0};
            triangles.push_back({a, b, c});
            triangles.push_back({a, c, d});
        }
    }
    auto surface = std::make_shared<SurfaceNavigationProvider>();
    if (!surface->build(TriangleSoup(std::move(triangles))))
        return false;
    auto budget = std::make_shared<RetainedMemoryBudget>(32'768);
    MultiDomainPlanner planner(NavigationTransitionGenerationSettings{}, budget);
    if (!planner.registerProvider(surface))
        return false;
    const auto retainedMetadata = budget->used();
    const Vec3 start{0.25F, 0.25F, 0}, goal{63.75F, 63.75F, 0};
    const auto result = planner.findPath(start, goal);
    bool ok = require(result.query.status == PathStatus::budgetExceeded && result.query.path.empty()
                          && budget->used() == retainedMetadata,
                      "Surface provider scratch must share the planner budget, not bypass it");
    QueryOptions options;
    const auto policy = options.pathPolicy();
    auto roomy = std::make_shared<RetainedMemoryBudget>(2'097'152);
    options.execution.memoryBudget = roomy;
    const auto overridden = planner.findPath(start, goal, options);
    ok &= require(overridden.query.status == PathStatus::budgetExceeded
                      && options.execution.memoryBudget == roomy && roomy->used() == 0
                      && options.pathPolicy() == policy,
                  "an incoming budget cannot bypass the owning planner or change cache policy");
    const auto reference = surface->findPath(start, goal);
    std::size_t refusals{}, successes{};
    for (const std::size_t available : {0U, 128U, 4096U, 32'768U, 196'608U, 262'144U, 524'288U}) {
        auto pressure = roomy->tryReserve(roomy->maximum() - available);
        if (!pressure)
            return false;
        const auto queried = surface->findPath(start, goal, options);
        if (queried) {
            ++successes;
            ok &= require(reference && queried.path.length == reference.path.length
                              && queried.path.points.size() == reference.path.points.size()
                              && queried.path.expandedNodes == reference.path.expandedNodes,
                          "admission must preserve Surface route geometry and search results");
            for (std::size_t i = 0;
                 i < queried.path.points.size() && reference && i < reference.path.points.size();
                 ++i)
                ok &= require(queried.path.points[i].position == reference.path.points[i].position,
                              "budgeted Surface route must retain every fold crossing");
        } else {
            ++refusals;
            ok &= require(queried.status == PathStatus::budgetExceeded && queried.path.empty(),
                          "scratch exhaustion must not publish a partial or malformed route");
        }
        ok &= require(roomy->used() == pressure->bytes(),
                      "all Surface scratch must unwind after either success or rejection");
    }
    auto pressure = roomy->tryReserve(roomy->maximum());
    options.execution.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    ok &=
        require(pressure && surface->findPath(start, goal, options).status == PathStatus::cancelled,
                "cancellation must be observed before allocating Surface search storage");
    options.execution.cancellationFlag.reset();
    pressure.reset();
    const auto retried = surface->findPath(start, goal, options);
    return ok
           && require(refusals > 0 && successes > 0 && retried && roomy->used() == 0,
                      "released pressure must allow reuse of the unchanged Surface provider");
}
} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    ok &= surfaceScratchAdmission();
    const TriangleSoup geometry = makeFloorWallCeiling();
    auto surface = std::make_shared<SurfaceNavigationProvider>();
    SurfaceBuildSettings settings;
    settings.maximumProjectionDistance = 0.5F;
    const SurfaceBuildResult built = surface->build(geometry, settings);
    ok &= require(built && built.patchCount == 6 && built.edgeCount == 5 && surface->valid()
                      && surface->domain() == navigation_domains::surface,
                  "surface provider must build a linked arbitrary-orientation graph");

    const PathResult gravityPath = surface->findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F});
    QueryOptions slowTurns;
    slowTurns.trajectory.maximumSpeed = 4;
    slowTurns.trajectory.maximumLateralAcceleration = .01F;
    const auto paced = surface->findPath({.5F, .5F, .2F}, {1.5F, .5F, 1.8F}, slowTurns);
    bool curvatureLimited = false;
    ok &= require(paced && paced.path.points.size() == gravityPath.path.points.size(),
                  "Surface speed policy must preserve the intrinsic route");
    for (const auto& point : paced.path.points) {
        ok &= require(point.recommendedSpeed > 0 && point.recommendedSpeed <= 4,
                      "Surface must publish a bounded positive speed recommendation");
        if (point.curvature > 1e-5F) {
            curvatureLimited = true;
            ok &= require(std::abs(point.recommendedSpeed - std::sqrt(.01F / point.curvature))
                              < 1e-5F,
                          "Surface corner speed must honor lateral acceleration");
        }
    }
    ok &= require(curvatureLimited, "Surface folds must participate in the common speed envelope");
    ok &= require(gravityPath && gravityPath.path.points.size() >= 5
                      && gravityPath.path.expandedNodes > 0
                      && gravityPath.path.volumeRevision == surface->revision(),
                  "surface path must cross floor, wall and ceiling patches");
    ok &= require(distance(gravityPath.path.points.front().position, {0.5F, 0.5F, 0.0F}) < 0.001F
                      && distance(gravityPath.path.points.back().position, {1.5F, 0.5F, 2.0F})
                             < 0.001F,
                  "surface endpoints must be projected onto their triangles");
    ok &= require(gravityPath.path.topology.size() == 1
                      && gravityPath.path.topology.front().geometry.valid()
                      && gravityPath.path.topology.front().geometry.snapshot->domain
                             == navigation_domains::surface,
                  "Surface must retain its selected immutable triangle corridor");
    ok &= require(std::abs(gravityPath.path.length - std::sqrt(26.0F)) < 0.001F,
                  "unfolded floor-wall-ceiling route must follow the straight intrinsic path");
    for (std::size_t i = 1; i < gravityPath.path.points.size(); ++i) {
        for (int sample = 0; sample <= 20; ++sample) {
            const auto point = lerp(gravityPath.path.points[i - 1].position,
                                    gravityPath.path.points[i].position,
                                    static_cast<float>(sample) / 20.0F);
            const auto support = surface->project(point, 0.0001F);
            ok &= require(support.has_value(),
                          "every Surface route segment must remain on floor, wall or ceiling, "
                          "including folds");
        }
    }
    const auto samePatch = surface->findPath({0.2F, 0.1F, 0}, {1.3F, 0.2F, 0});
    const auto shortFold = surface->findPath({1, 1.999996F, 0}, {1, 2, 0.000004F});
    ok &= require(shortFold && shortFold.path.points.size() >= 3,
                  "near-coincident points must not erase a real surface fold");
    for (std::size_t i = 1; i < shortFold.path.points.size(); ++i) {
        const auto a = shortFold.path.points[i - 1].position;
        const auto b = shortFold.path.points[i].position;
        ok &= require((a.z == 0 && b.z == 0) || (a.y == 2 && b.y == 2),
                      "even a microscopic folded route must not become a free-space chord");
    }
    ok &= require(
        samePatch && samePatch.path.points.size() == 2
            && std::abs(samePatch.path.length - distance(Vec3{0.2F, 0.1F, 0}, Vec3{1.3F, 0.2F, 0}))
                   < 0.0001F,
        "a same-triangle query must not detour through the triangle center");
    const auto retainedCorridor = gravityPath.path.topology.empty()
                                      ? std::shared_ptr<const NavigationCorridorSnapshot>{}
                                      : gravityPath.path.topology.front().geometry.snapshot;

    const auto patches = surface->patches();
    ok &=
        require(patches.size() == 6 && patches[2].normal.y < -0.99F && patches[4].normal.z < -0.99F,
                "surface patches must preserve wall and ceiling gravity normals");
    const std::array<Vec3, 2> projectionPoints{Vec3{0.5F, 0.5F, 0.2F}, Vec3{1.5F, 2.2F, 1.0F}};
    const auto surfaceProjections = surface->projectBatch(projectionPoints);
    ok &= require(surfaceProjections.size() == 2 && surfaceProjections[0] && surfaceProjections[1]
                      && surfaceProjections[1]->normal.y < -0.99F,
                  "surface projection batches must retain patch position and normal");
    const std::uint64_t initialRevision = surface->revision();
    ok &= require(surface->setPatchEnabled(3, false) && surface->setPatchEnabled(4, false)
                      && surface->revision() > initialRevision
                      && surface->findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F}).status
                             == PathStatus::noPath,
                  "localized surface updates must invalidate blocked gravity routes");
    ok &= require(retainedCorridor && retainedCorridor->valid()
                      && retainedCorridor->cells.size() >= 3,
                  "captured Surface geometry must survive provider activation changes");
    ok &= require(surface->setPatchEnabled(3, true) && surface->setPatchEnabled(4, true),
                  "surface patches must be restorable without a full rebuild");

    for (int repeat = 0; repeat < 8; ++repeat) {
        SurfaceNavigationProvider rebuilt;
        const auto builtAgain = rebuilt.build(geometry, settings);
        const auto route = rebuilt.findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F});
        ok &= require(builtAgain && route
                          && route.path.points.size() == gravityPath.path.points.size(),
                      "independent builds must choose the same Surface corridor deterministically");
        if (route && route.path.points.size() == gravityPath.path.points.size())
            for (std::size_t i = 0; i < route.path.points.size(); ++i)
                ok &= require(route.path.points[i].position == gravityPath.path.points[i].position,
                              "unordered edge storage must not change geometric path output");
        if (route && !route.path.topology.empty())
            ok &= require(route.path.topology.front().geometry.snapshot->source
                              != retainedCorridor->source,
                          "separate Surface generations must not alias corridor cell identities");
    }

    const auto rotate = [](Vec3 point) { return Vec3{point.x + 10, point.z - 20, 30 - point.y}; };
    std::vector<Triangle> rotatedTriangles;
    for (const auto& triangle : geometry.contiguousTriangles())
        rotatedTriangles.push_back({rotate(triangle.a), rotate(triangle.b), rotate(triangle.c)});
    Path retainedRotated;
    {
        SurfaceNavigationProvider rotated;
        ok &= require(
            static_cast<bool>(rotated.build(TriangleSoup(std::move(rotatedTriangles)), settings)),
            "rotated Surface fixture must build");
        const auto route = rotated.findPath(rotate({0.5F, 0.5F, 0.2F}), rotate({1.5F, 0.5F, 1.8F}));
        ok &= require(route && std::abs(route.path.length - std::sqrt(26.0F)) < 0.001F,
                      "unfolding must be invariant under a rigid change of world axes");
        if (route)
            retainedRotated = route.path;
    }
    ok &= require(!retainedRotated.topology.empty()
                      && retainedRotated.topology.front().geometry.valid(),
                  "Surface corridors must outlive destruction of their provider");

    // A concave corridor must pull tight around its inner corner, never cut through the void.
    std::vector<Triangle> elbowTriangles;
    const auto square = [&](float x, float y) {
        const Vec3 a{x, y, 0}, b{x + 1, y, 0}, c{x + 1, y + 1, 0}, d{x, y + 1, 0};
        elbowTriangles.push_back({a, b, c});
        elbowTriangles.push_back({a, c, d});
    };
    for (int x = 0; x < 4; ++x)
        square(static_cast<float>(x), 0);
    for (int y = 1; y < 4; ++y)
        square(3, static_cast<float>(y));
    SurfaceNavigationProvider elbow;
    ok &= require(static_cast<bool>(elbow.build(TriangleSoup(std::move(elbowTriangles)), settings)),
                  "concave Surface fixture must build");
    for (const bool reverse : {false, true}) {
        const Vec3 a{0.25F, 0.5F, 0}, b{3.5F, 3.75F, 0};
        const auto route = elbow.findPath(reverse ? b : a, reverse ? a : b);
        ok &= require(route && route.path.length > 5.5F && route.path.length < 5.6F,
                      "concave funnel must take the taut route in both directions");
        for (std::size_t i = 1; i < route.path.points.size(); ++i)
            for (int sample = 0; sample <= 20; ++sample) {
                const auto point = lerp(route.path.points[i - 1].position,
                                        route.path.points[i].position,
                                        static_cast<float>(sample) / 20.0F);
                ok &= require(point.y <= 1.0001F || point.x >= 2.9999F,
                              "concave funnel must not cross the missing interior");
            }
    }

    auto runtimeGeometry = std::make_shared<TriangleSoup>(makeFloorWallCeiling());
    SurfaceNavigationRuntime runtime;
    SurfaceTileDescriptor runtimeTile;
    runtimeTile.id = 1;
    runtimeTile.bounds = {{0.0F, 0.0F, 0.0F}, {2.0F, 2.0F, 2.0F}};
    runtimeTile.loader = [runtimeGeometry] { return runtimeGeometry; };
    runtimeTile.estimatedBytes = 4'096;
    const auto runtimeInvoker = runtime.addInvoker({1.0F, 1.0F, 1.0F}, 4.0F, 6.0F);
    ok &= require(runtime.registerTile(std::move(runtimeTile)) && runtimeInvoker && runtime.update()
                      && runtime.stats().loadedTiles == 1 && runtime.project({0.5F, 0.5F, 0.2F})
                      && runtime.findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F})
                      && runtime.rebuildTile(1, *runtimeGeometry)
                      && runtime.stats().rebuildCount == 1,
                  "surface runtime must stream, query and atomically rebuild tiles");

    SurfaceNavigationProvider constrained;
    SurfaceBuildSettings constrainedSettings = settings;
    constrainedSettings.maximumNormalAngleDegrees = 45.0F;
    ok &= require(constrained.build(geometry, constrainedSettings)
                      && constrained.findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F}).status
                             == PathStatus::noPath,
                  "normal-angle constraints must reject impossible gravity changes");
    const TriangleSoup weldedGeometry({
        Triangle{{0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}},
        Triangle{{1.00005F, 0.0F, 0.0F}, {1.0F, 1.0F, 0.0F}, {0.0F, 1.00005F, 0.0F}},
    });
    SurfaceNavigationProvider welded;
    const auto weldedBuild = welded.build(weldedGeometry, settings);
    ok &= require(weldedBuild && weldedBuild.edgeCount == 1
                      && welded.findPath({0.2F, 0.2F, 0.1F}, {0.8F, 0.8F, 0.1F}),
                  "edge welding must cross spatial-hash cell boundaries");
    SurfaceBuildSettings limited = settings;
    limited.maximumTriangles = 5;
    SurfaceNavigationProvider budgeted;
    ok &= require(budgeted.build(geometry, limited).status == SurfaceBuildStatus::budgetExceeded,
                  "surface construction must enforce its triangle budget");
    QueryOptions unsupportedRadius;
    std::array<QueryOptions, 6> invalidPolicies;
    invalidPolicies[0].search.algorithm = static_cast<SearchAlgorithm>(999);
    invalidPolicies[1].traversal.preferredClearance = -1.0F;
    invalidPolicies[2].postProcessing.postProcessCostTolerance =
        std::numeric_limits<float>::quiet_NaN();
    invalidPolicies[3].trajectory.maximumSpeed = 0.0F;
    invalidPolicies[4].hierarchy.enabled = true;
    invalidPolicies[4].hierarchy.maximumExpandedNodes = 0;
    invalidPolicies[5].kinematic.minimumTurningRadius = -1.0F;
    for (const auto& options : invalidPolicies) {
        ok &= require(!options.valid(), "invalid-policy fixture must violate the common contract");
        ok &= require(welded.findPath({0.2F, 0.2F, 0.1F}, {0.8F, 0.8F, 0.1F}, options).status
                          == PathStatus::invalidRequest,
                      "Surface must enforce every common QueryOptions validity contract");
    }
    QueryOptions voxelHeuristic;
    voxelHeuristic.policies.heuristicCalculator = std::make_shared<NavigationEuclideanHeuristic>();
    ok &= require(welded.findPath({0.2F, 0.2F, 0.1F}, {0.8F, 0.8F, 0.1F}, voxelHeuristic).status
                      == PathStatus::invalidRequest,
                  "Surface must not silently ignore an unsupported voxel heuristic callback");
    unsupportedRadius.traversal.agentRadius = 0.5F;
    ok &= require(surface->findPath({}, {}, unsupportedRadius).status == PathStatus::invalidRequest,
                  "surface clearance requests must fail until clearance is baked");
    QueryOptions preCancelled;
    preCancelled.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    ok &= require(surface->findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F}, preCancelled).status
                      == PathStatus::cancelled,
                  "surface queries must honor cooperative cancellation");
    QueryOptions expired;
    expired.execution.deadline = std::chrono::steady_clock::now() - std::chrono::milliseconds(1);
    ok &= require(surface->findPath({0.5F, 0.5F, 0.2F}, {1.5F, 0.5F, 1.8F}, expired).status
                      == PathStatus::timedOut,
                  "surface queries must honor caller deadlines");

    const auto volume =
        Volume::empty({{3.0F, -4.0F, -4.0F}, {11.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 4'096});
    ok &= require(static_cast<bool>(volume),
                  "surface-to-volume fixture must build its Navigation domain");
    if (volume) {
        MultiDomainPlanner planner;
        const auto surfaceId = planner.registerProvider(surface);
        const auto volumeId =
            planner.registerProvider(std::make_shared<VolumeNavigationProvider>(volume.volume));
        NavDomainTransition gravityTransition;
        if (surfaceId && volumeId) {
            gravityTransition.fromProvider = *surfaceId;
            gravityTransition.toProvider = *volumeId;
        }
        gravityTransition.entry = {1.5F, 0.5F, 2.0F};
        gravityTransition.exit = {3.5F, 0.5F, 2.0F};
        gravityTransition.action = NavAction::fromName("test.change-gravity");
        gravityTransition.traversalCost = 2.0F;
        const auto transition = planner.addTransition(gravityTransition);
        const auto combined = planner.findPath({0.5F, 0.5F, 0.2F}, {10.5F, 0.5F, 2.0F});
        ok &=
            require(surfaceId && volumeId && transition && combined && combined.segments.size() == 2
                        && combined.segments.front().domain == navigation_domains::surface
                        && combined.segments.back().domain == navigation_domains::volume
                        && combined.transitions.size() == 1
                        && combined.transitions.front().action
                               == NavAction::fromName("test.change-gravity"),
                    "surface paths must compose with Navigation through the unified graph");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
