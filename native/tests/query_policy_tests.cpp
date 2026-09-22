#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <thread>
#include <utility>

#include "coordination_path_support.h"
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
using namespace beyond_the_stars;
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}
TriangleSoup floor(float s) {
    return TriangleSoup({{{-4 * s, -4 * s, 0}, {4 * s, -4 * s, 0}, {4 * s, 4 * s, 0}},
                         {{-4 * s, -4 * s, 0}, {4 * s, 4 * s, 0}, {-4 * s, 4 * s, 0}}});
}
bool contract(const INavigationProvider& provider, Vec3 start, Vec3 goal) {
    bool ok = true;
    ok &= coordination_test::verifyCongestion(provider, start, goal);
    ok &= coordination_test::verifyCongestion(provider, goal, start);
    auto callbacks = std::make_shared<NavigationQueryCallbacks>();
    std::array<unsigned, 3> calls{};
    callbacks
        ->filter([&](const QueryPolicyContext& c) {
            ++calls[0];
            ok &= require(c.domain == provider.domain() && c.from.finite() && c.to.finite(),
                          "spatial callback metadata");
            return true;
        })
        .traversalCost([&](const QueryPolicyContext&) {
            ++calls[1];
            return 0.F;
        })
        .heuristic([&](const QueryPolicyContext& c) {
            ++calls[2];
            ok &= require(c.defaultValue != 0.F || c.from == c.to,
                          "terminal heuristic must describe the goal position");
            return 0.F;
        });
    QueryOptions options;
    options.customPolicy(callbacks);
    for (auto algorithm : {SearchAlgorithm::aStar, SearchAlgorithm::dijkstra}) {
        options.search.algorithm = algorithm;
        calls = {};
        auto path = provider.findPath(start, goal, options);
        ok &= require(path && path.path.cost == 0, "zero host cost must be honored");
        ok &= require(calls[0] > 0 && calls[1] > 0, "filter and cost must execute");
        if (algorithm == SearchAlgorithm::dijkstra)
            ok &= require(calls[2] == 0, "Dijkstra must not call custom heuristic");
        auto estimated = provider.estimatePath(start, goal, options);
        ok &= require(estimated && estimated.cost == 0, "custom estimate must match path cost");
        std::swap(start, goal);
    }
    callbacks->filter([](const QueryPolicyContext&) { return false; });
    for (auto target : {goal, start}) {
        auto rejected = provider.findPath(start, target, options);
        ok &= require(!rejected && rejected.path.points.empty(),
                      "filter bypassed by trivial or reconstructed path");
    }
    callbacks->filter(
        [](const QueryPolicyContext&) -> bool { throw std::runtime_error("host fault"); });
    auto rejected = provider.findPath(start, goal, options);
    ok &= require(rejected.status == PathStatus::invalidRequest && rejected.path.points.empty(),
                  "host exception must invalidate whole query");
    callbacks->filter([](const QueryPolicyContext&) { return true; });
    for (float bad :
         {-1.F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        callbacks->traversalCost([bad](const QueryPolicyContext&) { return bad; });
        rejected = provider.findPath(start, goal, options);
        ok &= require(rejected.status == PathStatus::invalidRequest && rejected.path.points.empty(),
                      "invalid cost must fail closed");
    }
    callbacks->traversalCost([](const QueryPolicyContext& c) { return c.defaultValue; });
    ok &= require(static_cast<bool>(provider.findPath(start, goal, options)),
                  "failure state must be query-local");
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    options.execution.cancellationFlag = cancelled;
    callbacks->filter([&](const QueryPolicyContext&) {
        *cancelled = true;
        return true;
    });
    rejected = provider.findPath(start, goal, options);
    ok &= require(rejected.status == PathStatus::cancelled && rejected.path.points.empty(),
                  "callback cancellation must not publish a final path");
    options.execution.cancellationFlag.reset();
    callbacks->filter([&](const QueryPolicyContext&) {
        options.execution.deadline = std::chrono::steady_clock::now();
        return true;
    });
    rejected = provider.findPath(start, goal, options);
    ok &= require(rejected.status == PathStatus::timedOut && rejected.path.points.empty(),
                  "callback deadline must not publish a final path");
    return ok;
}
bool domains() {
    bool ok = true;
    for (float scale : {.25F, 1.F, 16.F}) {
        VolumeBuildSettings vs;
        vs.voxelSize = scale;
        auto volume =
            Volume::empty({{-4 * scale, -4 * scale, -4 * scale}, {4 * scale, 4 * scale, 4 * scale}},
                          vs)
                .volume;
        if (!volume)
            return false;
        auto flight = std::make_shared<VolumeNavigationProvider>(volume);
        ok &= contract(*flight, {-2 * scale, -scale, 0}, {2 * scale, scale, 0});
        ok &= contract(*flight,
                       {.1F * scale, .1F * scale, .1F * scale},
                       {.3F * scale, .3F * scale, .1F * scale});
        auto surface = std::make_shared<SurfaceNavigationProvider>();
        if (!surface->build(floor(scale)))
            return false;
        ok &= contract(*surface, {-2 * scale, -scale, 0}, {2 * scale, scale, 0});
        ok &= contract(*surface, {-2 * scale, -3 * scale, 0}, {-scale, -3 * scale, 0});
#if defined(BEYONDTHESTARS_HAS_GROUND)
        GroundBuildSettings gs;
        gs.cellSize = scale * .25F;
        gs.cellHeight = scale * .125F;
        gs.agentRadius = scale * .25F;
        gs.agentHeight = scale;
        gs.maximumClimb = gs.maximumJumpRise = scale * .25F;
        gs.maximumGeneratedLinks = 0;
        gs.maximumVerticesPerPolygon = 3;
        GroundNavigationProvider ground;
        if (!ground.build(floor(scale),
                          {{-4 * scale, -4 * scale, -scale}, {4 * scale, 4 * scale, 4 * scale}},
                          gs))
            return false;
        ok &= contract(ground, {-2 * scale, -scale, 0}, {2 * scale, scale, 0});
        ok &= contract(ground, {-2 * scale, -2 * scale, 0}, {-scale, -2 * scale, 0});
#endif
        NavigationTransform transform;
        transform.translation = {100 * scale, 20 * scale, 30 * scale};
        NavigationReferenceFrameProvider framed(789, surface, transform);
        auto callbacks = std::make_shared<NavigationQueryCallbacks>();
        unsigned count{};
        callbacks->filter([&](const QueryPolicyContext& c) {
            ++count;
            ok &= require(c.referenceFrame == 789 && c.from.x > 90 * scale && c.to.x > 90 * scale,
                          "moving frame callbacks must use caller positions and frame identity");
            return true;
        });
        QueryOptions options;
        options.customPolicy(callbacks);
        auto result = framed.findPath(transform.transformPoint({-scale, 0, 0}),
                                      transform.transformPoint({scale, 0, 0}),
                                      options);
        ok &= require(result && count > 0, "moving frame policy invocation");
    }
    return ok;
}
struct Owner {
    std::atomic<int> references, calls;
    std::atomic<bool> resume{true}, entered{false};
};
void BTS_NATIVE_CALL retain(void* data) {
    ++static_cast<Owner*>(data)->references;
}
void BTS_NATIVE_CALL release(void* data) {
    --static_cast<Owner*>(data)->references;
}
BtsNavigationStatus BTS_NATIVE_CALL evaluate(void* data,
                                             const BtsQueryPolicyContext* c,
                                             float* value) {
    auto& owner = *static_cast<Owner*>(data);
    ++owner.calls;
    owner.entered = true;
    while (!owner.resume.load())
        std::this_thread::yield();
    *value = c->operation == BTS_QUERY_POLICY_FILTER ? 1.F : 0.F;
    return BTS_NAVIGATION_SUCCESS;
}
bool cOwnership() {
    Owner owner;
    BtsQueryPolicySettings settings = BTS_QUERY_POLICY_SETTINGS_INIT;
    settings.operations = 7;
    settings.user_data = &owner;
    settings.evaluate = evaluate;
    settings.retain = retain;
    settings.release = release;
    BtsNavigationQueryPolicy* policy{};
    bool ok =
        require(bts_navigation_query_policy_create(&settings, &policy) == BTS_NAVIGATION_SUCCESS
                    && owner.references == 1,
                "C callback ownership retain");
    BtsNavigationVolumeCreateInfo volumeSettings = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    volumeSettings.bounds = {{0, 0, 0}, {8, 8, 8}};
    volumeSettings.voxel_size = 1;
    BtsNavigationVolume* volume{};
    BtsNavigationWorldCreateInfo worldSettings = BTS_NAVIGATION_WORLD_CREATE_INFO_INIT;
    BtsNavigationWorld* world{};
    BtsNavigationSnapshot* snapshot{};
    BtsNavigationSchedulerCreateInfo schedulerSettings = BTS_NAVIGATION_SCHEDULER_CREATE_INFO_INIT;
    BtsNavigationScheduler* scheduler{};
    ok &= require(
        bts_navigation_volume_create(&volumeSettings, &volume) == BTS_NAVIGATION_SUCCESS
            && bts_navigation_world_create(&worldSettings, &world) == BTS_NAVIGATION_SUCCESS
            && bts_navigation_world_add_volume(world, volume) == BTS_NAVIGATION_SUCCESS
            && bts_navigation_world_capture_snapshot(world, &snapshot) == BTS_NAVIGATION_SUCCESS
            && bts_navigation_scheduler_create(&schedulerSettings, &scheduler)
                   == BTS_NAVIGATION_SUCCESS,
        "C queued policy fixture");
    BtsNavigationAsyncQuery query = BTS_NAVIGATION_ASYNC_QUERY_INIT;
    query.path.start = {1.5F, 1.5F, 1.5F};
    query.path.goal = {6.5F, 6.5F, 6.5F};
    query.path.custom_policy = policy;
    BtsNavigationQuery* pending{};
    owner.resume = false;
    ok &= require(bts_navigation_scheduler_submit(scheduler, snapshot, &query, &pending)
                      == BTS_NAVIGATION_SUCCESS,
                  "C policy submission");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!owner.entered.load() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    ok &= require(owner.entered, "C policy worker did not enter callback");
    bts_navigation_query_policy_destroy(policy);
    policy = nullptr;
    ok &= require(owner.references == 1, "queued native query must retain C callback owner");
    owner.resume = true;
    ok &= require(bts_navigation_query_wait(pending, 10000) == BTS_NAVIGATION_SUCCESS,
                  "C queued callback completion");
    BtsNavigationPath* result{};
    ok &= require(bts_navigation_query_get_result(pending, &result) == BTS_NAVIGATION_SUCCESS
                      && owner.calls > 0,
                  "C callbacks lost before execution");
    bts_navigation_path_destroy(result);
    bts_navigation_query_destroy(pending);
    bts_navigation_scheduler_destroy(scheduler);
    bts_navigation_snapshot_destroy(snapshot);
    bts_navigation_world_destroy(world);
    bts_navigation_volume_destroy(volume);
    bts_navigation_query_policy_destroy(policy);
    ok &= require(owner.references == 0, "C callback ownership release");
    settings.release = nullptr;
    policy = nullptr;
    ok &= require(bts_navigation_query_policy_create(&settings, &policy)
                          == BTS_NAVIGATION_INVALID_ARGUMENT
                      && !policy && owner.references == 0,
                  "unpaired callback ownership must fail");
    return ok;
}
bool detour(const char* output) {
    VolumeBuildSettings settings;
    settings.voxelSize = 1;
    auto volume = Volume::empty({{-4, -4, -4}, {4, 4, 4}}, settings).volume;
    if (!volume)
        return false;
    VolumeNavigationProvider provider(volume);
    Vec3 start{-2.5F, -.5F, .5F}, goal{2.5F, -.5F, .5F};
    const auto baseline = provider.findPath(start, goal);
    auto allowed = [](const QueryPolicyContext& c) {
        if ((c.from.x < 0 && c.to.x < 0) || (c.from.x > 0 && c.to.x > 0))
            return true;
        const float dx = c.to.x - c.from.x;
        if (dx == 0)
            return c.from.y >= 1.25F && c.to.y >= 1.25F;
        return c.from.y + (c.to.y - c.from.y) * (-c.from.x / dx) >= 1.25F;
    };
    auto callbacks = std::make_shared<NavigationQueryCallbacks>();
    callbacks->filter(allowed);
    QueryOptions options;
    options.customPolicy(callbacks);
    options.postProcessing.smoothingSubdivisions = 2;
    bool ok = require(static_cast<bool>(baseline), "detour baseline");
    std::ofstream file;
    if (output) {
        file.open(output);
        file << "algorithm,kind,x,y,z\n";
    }
    auto write = [&](int algorithm, const char* kind, const PathResult& result) {
        if (file.is_open())
            for (const auto& point : result.path.points)
                file << algorithm << ',' << kind << ',' << point.position.x << ','
                     << point.position.y << ',' << point.position.z << '\n';
    };
    write(-1, "default", baseline);
    for (auto algorithm : {SearchAlgorithm::aStar,
                           SearchAlgorithm::thetaStar,
                           SearchAlgorithm::lazyThetaStar,
                           SearchAlgorithm::kinematicAStar,
                           SearchAlgorithm::dijkstra}) {
        options.search.algorithm = algorithm;
        for (int direction = 0; direction < 2; ++direction) {
            const auto route = provider.findPath(start, goal, options);
            ok &= require(route && route.path.length > baseline.path.length,
                          "host restriction must cause an alternate route, including smoothing");
            if (route)
                for (std::size_t i = 1; i < route.path.points.size(); ++i) {
                    QueryPolicyContext c{};
                    c.from = route.path.points[i - 1].position;
                    c.to = route.path.points[i].position;
                    ok &= require(allowed(c), "shortcut crossed host restriction");
                }
            if (direction == 0)
                write(static_cast<int>(algorithm), "policy", route);
            std::swap(start, goal);
        }
    }
    return ok;
}
} // namespace
int main(int argc, char** argv) {
    bool ok = domains();
    ok &= cOwnership();
    ok &= detour(argc > 1 ? argv[1] : nullptr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
