#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/motion/trajectory/ground_trajectory_constraint.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
using namespace beyond_the_stars;
bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool contract(const INavigationProvider& provider,
              Vec3 start,
              Vec3 goal,
              NavigationCorridorGeometry geometry,
              SearchAlgorithm algorithm = SearchAlgorithm::aStar) {
    bool ok = true;
    for (int direction = 0; direction < 2; ++direction) {
        QueryOptions options;
        options.search.algorithm = algorithm;
        options.postProcessing.corridor(4096);
        const auto route = provider.findPath(start, goal, options);
        if (!require(route && route.path.topology.size() == 1, "missing selected topology"))
            return false;
        const auto& view = route.path.topology.front().geometry;
        ok &= require(view.valid() && view.snapshot->geometry == geometry
                          && view.snapshot->domain == provider.domain(),
                      "wrong corridor semantics");
        ok &= require(view.cells().size() <= 4096, "corridor exceeds admission limit");
        auto bounded = options;
        bounded.postProcessing.corridor(1);
        if (view.cells().size() > 1) {
            const auto denied = provider.findPath(start, goal, bounded);
            ok &=
                require(denied.status == PathStatus::budgetExceeded && denied.path.topology.empty(),
                        "partial corridor must not be published as complete");
        }
        ok &=
            require(options.pathPolicy() != bounded.pathPolicy(), "cache omitted corridor policy");
        std::swap(start, goal);
    }
    return ok;
}

bool volumeCases() {
    bool ok = true;
    for (float scale : {.25F, 1.F, 16.F}) {
        VolumeBuildSettings settings;
        settings.voxelSize = scale;
        auto volume =
            Volume::empty({{-4 * scale, -4 * scale, -4 * scale}, {4 * scale, 4 * scale, 4 * scale}},
                          settings)
                .volume;
        if (!require(static_cast<bool>(volume), "volume build"))
            return false;
        const auto start = volume->voxelCenter({1, 1, 1});
        const auto goal = volume->voxelCenter({6, 6, 6});
        for (int edited = 0; edited < 2; ++edited) {
            VolumeNavigationProvider provider(volume);
            for (const auto algorithm : {SearchAlgorithm::aStar,
                                         SearchAlgorithm::thetaStar,
                                         SearchAlgorithm::lazyThetaStar,
                                         SearchAlgorithm::kinematicAStar,
                                         SearchAlgorithm::dijkstra})
                ok &=
                    contract(provider, start, goal, NavigationCorridorGeometry::volume, algorithm);
            const auto legacy = provider.findPath(start, goal);
            ok &= require(legacy && legacy.path.topology.empty(),
                          "legacy volume query gained geometry cost");
            QueryOptions options;
            options.postProcessing.corridor(4096);
            const auto route = provider.findPath(start, goal, options);
            if (!route || route.path.topology.empty())
                return false;
            ok &=
                require(route.path.length == legacy.path.length, "corridor capture rerouted path");
            const auto saved = route.path.topology.front().geometry.snapshot;
            ok &= require(saved->revision == volume->revision(), "wrong capture generation");
            auto wrongSurface = std::make_shared<NavigationCorridorSnapshot>(*saved);
            wrongSurface->domain = navigation_domains::ground;
            ok &= require(!GroundTrajectoryConstraint(wrongSurface, .1F, 65536).valid(),
                          "volume faces must never be used as Ground support");
            for (const auto& cell : saved->cells) {
                ok &= require(cell.vertexCount == 8 && cell.triangleCount == 12 && !cell.transition,
                              "volume cell must describe a closed box");
                Vec3 center{};
                for (std::size_t i = 0; i < cell.vertexCount; ++i)
                    center += saved->vertices[cell.firstVertex + i] / 8.F;
                const auto voxel = volume->worldToVoxel(center);
                ok &= require(voxel && volume->traversable(*voxel), "captured occupied voxel");
                if (voxel) {
                    const auto bounds = volume->voxelBounds(*voxel);
                    for (std::size_t i = 0; i < cell.vertexCount; ++i) {
                        const auto p = saved->vertices[cell.firstVertex + i];
                        ok &= require((p.x == bounds.min.x || p.x == bounds.max.x)
                                          && (p.y == bounds.min.y || p.y == bounds.max.y)
                                          && (p.z == bounds.min.z || p.z == bounds.max.z),
                                      "cell geometry differs from native voxel bounds");
                    }
                }
            }
            const auto oldRevision = saved->revision;
            volume->setOccupied(Int3{3 + edited, 3, 3}, true);
            ok &= require(saved->valid() && saved->revision == oldRevision
                              && volume->revision() != oldRevision,
                          "mutation corrupted retained capture");
            options.execution.cancellationFlag = std::make_shared<std::atomic_bool>(true);
            const auto cancelled = provider.findPath(start, goal, options);
            ok &= require(cancelled.status == PathStatus::cancelled
                              && cancelled.path.topology.empty(),
                          "cancelled query published corridor");
        }
    }
    return ok;
}

bool surfaceCases() {
    const TriangleSoup geometry(
        {{{0, 0, 0}, {4, 0, 0}, {4, 4, 0}}, {{0, 0, 0}, {4, 4, 0}, {0, 4, 0}}});
    SurfaceNavigationProvider surface;
    if (!require(static_cast<bool>(surface.build(geometry)), "surface build"))
        return false;
    bool ok = contract(surface, {3, 1, 0}, {1, 3, 0}, NavigationCorridorGeometry::surface);
#if defined(BEYONDTHESTARS_HAS_GROUND)
    GroundBuildSettings settings;
    settings.minimumRegionSize = 0;
    settings.mergedRegionSize = 0;
    settings.maximumGeneratedLinks = 0;
    GroundNavigationProvider ground;
    if (!require(static_cast<bool>(ground.build(geometry, {{0, 0, -1}, {4, 4, 4}}, settings)),
                 "ground build"))
        return false;
    ok &= contract(ground, {3, 1, 0}, {1, 3, 0}, NavigationCorridorGeometry::surface);
#endif
    return ok;
}

bool movingCorridor(const std::shared_ptr<const INavigationProvider>& provider,
                    Vec3 start,
                    Vec3 goal) {
    NavigationReferenceFrameSystem frames;
    NavigationTransform initial;
    initial.translation = {17, -8, 3};
    initial.forward = {0, 1, 0};
    const auto id = frames.registerFrame(provider, initial);
    if (!id)
        return false;
    QueryOptions options;
    options.postProcessing.corridor(4096);
    const auto local = provider->findPath(start, goal, options);
    const auto world = frames.provider(*id)->findPath(
        initial.transformPoint(start), initial.transformPoint(goal), options);
    if (!require(local && world && !world.path.topology.empty(), "framed corridor query"))
        return false;
    const auto localGeometry = local.path.topology.front().geometry.snapshot;
    const auto saved = world.path.topology.front().geometry.snapshot;
    bool ok =
        require(saved->referenceFrame == *id && saved->frameRevision == frames.frame(*id)->revision,
                "corridor lost frame provenance");
    for (std::size_t i = 0; i < localGeometry->vertices.size(); ++i)
        ok &=
            require(distance(saved->vertices[i], initial.transformPoint(localGeometry->vertices[i]))
                        < 1e-4F,
                    "frame transformed path but left corridor in local coordinates");
    NavigationTransform next;
    next.translation = {-5, 12, 9};
    next.forward = {0, 0, 1};
    next.up = {0, 1, 0};
    if (!frames.updateFrame(*id, next))
        return false;
    auto rebased = world.path;
    rebased.topology.push_back(rebased.topology.front());
    ok &= require(frames.rebase(rebased) && frames.pathCurrent(rebased), "rebase failed");
    const auto transformed = rebased.topology.front().geometry.snapshot;
    ok &= require(transformed != saved && rebased.topology.back().geometry.snapshot == transformed
                      && transformed->frameRevision != saved->frameRevision
                      && transformed->source == saved->source
                      && transformed->revision == saved->revision
                      && transformed->geometry == saved->geometry,
                  "rebase broke sharing or source provenance");
    for (std::size_t i = 0; i < localGeometry->vertices.size(); ++i) {
        ok &= require(
            distance(transformed->vertices[i], next.transformPoint(localGeometry->vertices[i]))
                < 1e-4F,
            "rebased corridor geometry incorrect");
        ok &=
            require(distance(saved->vertices[i], initial.transformPoint(localGeometry->vertices[i]))
                        < 1e-4F,
                    "rebase changed retained history");
    }
    auto rejected = world.path;
    rejected.referenceFrameRevisions.push_back({99999, 1, {}});
    ok &= require(!frames.rebase(rejected) && rejected.topology.front().geometry.snapshot == saved
                      && rejected.points.front().position == world.path.points.front().position,
                  "failed rebase partially published geometry");
    return ok;
}

bool frameCases() {
    VolumeBuildSettings settings;
    settings.voxelSize = 1;
    const auto volume = Volume::empty({{0, 0, 0}, {8, 8, 8}}, settings).volume;
    bool ok = movingCorridor(
        std::make_shared<VolumeNavigationProvider>(volume), {1.5F, 1.5F, 1.5F}, {6.5F, 6.5F, 6.5F});
    const TriangleSoup floor(
        {{{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}}, {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}}});
    auto surface = std::make_shared<SurfaceNavigationProvider>();
    if (!surface->build(floor))
        return false;
    ok &= movingCorridor(surface, {-3, -2, 0}, {3, 2, 0});
#if defined(BEYONDTHESTARS_HAS_GROUND)
    auto ground = std::make_shared<GroundNavigationProvider>();
    if (!ground->build(floor, {{-4, -4, -1}, {4, 4, 4}}))
        return false;
    ok &= movingCorridor(ground, {-3, -2, 0}, {3, 2, 0});
#endif
    return ok;
}
} // namespace

int main() {
    const bool volume = volumeCases();
    const bool surface = surfaceCases();
    const bool frames = frameCases();
    return volume && surface && frames ? EXIT_SUCCESS : EXIT_FAILURE;
}
