#include <rgn/engine/world/navigation_reference_frame_system.h>
#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/navigation/surface/surface_navigation_provider.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_observer.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>
#include <rgn/world/volume/volume_build_settings.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <thread>
#include <utility>
#include <vector>

#include "coordination_path_support.h"
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>

    #include "query_policy_detour_fixture.h"
#endif
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
using namespace rgn;
bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}
struct ControlObserver final : NavigationQueryObserver {
    unsigned calls{};
    void expanded(VolumeId, Int3, float) noexcept override {
        ++calls;
    }
};
bool inheritedDeadlines() {
    using Clock = std::chrono::steady_clock;
    const std::array deadlines{
        Clock::time_point::min(), Clock::time_point{}, Clock::time_point::max()};
    bool ok = true;
    for (const auto first : deadlines)
        for (const auto second : deadlines) {
            QueryControl child, parent;
            child.deadline = first;
            parent.deadline = second;
            query_detail::inheritQueryInterruption(child, parent);
            ok &= require(
                child.deadline == std::min(first, second) && parent.deadline == second,
                "nested controls keep the earliest absolute deadline without changing its source");
        }
    return ok;
}
bool inheritedSignals() {
    auto caller = std::make_shared<std::atomic_bool>(false);
    auto parentCaller = std::make_shared<std::atomic_bool>(false);
    auto first = std::make_shared<std::atomic_bool>(false);
    auto second = std::make_shared<std::atomic_bool>(false);
    QueryControl child, parent;
    child.cancellationFlag = caller;
    child.runtimeCancellationFlags = {second};
    parent.cancellationFlag = parentCaller;
    parent.runtimeCancellationFlags = {nullptr, first, second, first};
    query_detail::inheritQueryInterruption(child, parent);
    query_detail::inheritQueryInterruption(child, parent);
    bool ok = require(
        child.cancellationFlag == caller
            && child.runtimeCancellationFlags
                   == std::vector<execution_detail::CancellationSignal>{second, parentCaller, first}
            && parent.runtimeCancellationFlags.size() == 4,
        "inheritance preserves identities, source slots and first insertion order");
    child.deadline = std::chrono::steady_clock::time_point::min();
    for (const auto& flag : {caller, parentCaller, first, second}) {
        flag->store(true, std::memory_order_relaxed);
        ok &= require(query_detail::interruptionStatus(child) == PathStatus::cancelled,
                      "every inherited or caller signal cancels before timeout");
        flag->store(false, std::memory_order_relaxed);
    }
    return require(query_detail::interruptionStatus(child) == PathStatus::timedOut,
                   "clearing flags preserves the expired deadline")
           && ok;
}
bool inheritedOwnership() {
    QueryControl child;
    std::weak_ptr<const std::atomic_bool> signal;
    {
        QueryControl parent;
        parent.cancellationFlag = std::make_shared<std::atomic_bool>(false);
        signal = parent.cancellationFlag;
        query_detail::inheritQueryInterruption(child, parent);
    }
    bool ok = require(!signal.expired(), "child retains inherited signals after the source dies");
    child.runtimeCancellationFlags.clear();
    ok &= require(signal.expired(), "destroyed child entries release their signal owners");
    child.cancellationFlag = std::make_shared<std::atomic_bool>(false);
    query_detail::inheritQueryInterruption(child, child);
    query_detail::inheritQueryInterruption(child, child);
    return require(child.runtimeCancellationFlags.size() == 1
                       && child.runtimeCancellationFlags.front() == child.cancellationFlag,
                   "self-composition remains valid and does not accumulate duplicates")
           && ok;
}
bool interruptionQuotaScopes() {
    QueryOptions child;
    QueryControl parent;
    const auto observer = std::make_shared<ControlObserver>();
    const auto sourceObserver = std::make_shared<ControlObserver>();
    const auto budget = std::make_shared<RetainedMemoryBudget>(64);
    const auto sourceBudget = std::make_shared<RetainedMemoryBudget>(128);
    auto retained = budget->tryReserve(5);
    auto sourceRetained = sourceBudget->tryReserve(7);
    child.execution.observer = observer;
    child.execution.memoryBudget = budget;
    child.search.maximumExpandedNodes = 13;
    parent.observer = sourceObserver;
    parent.memoryBudget = sourceBudget;
    query_detail::inheritQueryInterruption(child.execution, parent);
    QueryControl empty;
    query_detail::inheritQueryInterruption(empty, parent);
    return require(
        retained && sourceRetained && budget->used() == 5 && sourceBudget->used() == 7
            && child.execution.memoryBudget == budget && child.execution.observer == observer
            && child.search.maximumExpandedNodes == 13 && !empty.memoryBudget && !empty.observer
            && parent.observer == sourceObserver && parent.memoryBudget == sourceBudget
            && observer->calls == 0 && sourceObserver->calls == 0,
        "interruption composition neither transfers ledgers/observers nor renews work quotas");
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
#if defined(RGN_HAS_GROUND)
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
void RGN_NATIVE_CALL retain(void* data) {
    ++static_cast<Owner*>(data)->references;
}
void RGN_NATIVE_CALL release(void* data) {
    --static_cast<Owner*>(data)->references;
}
RgnNavigationStatus RGN_NATIVE_CALL evaluate(void* data,
                                             const RgnQueryPolicyContext* c,
                                             float* value) {
    auto& owner = *static_cast<Owner*>(data);
    ++owner.calls;
    owner.entered = true;
    while (!owner.resume.load())
        std::this_thread::yield();
    *value = c->operation == RGN_QUERY_POLICY_FILTER ? 1.F : 0.F;
    return RGN_NAVIGATION_SUCCESS;
}
bool cOwnership() {
    Owner owner;
    RgnQueryPolicySettings settings = RGN_QUERY_POLICY_SETTINGS_INIT;
    settings.operations = 7;
    settings.user_data = &owner;
    settings.evaluate = evaluate;
    settings.retain = retain;
    settings.release = release;
    RgnNavigationQueryPolicy* policy{};
    bool ok =
        require(rgn_navigation_query_policy_create(&settings, &policy) == RGN_NAVIGATION_SUCCESS
                    && owner.references == 1,
                "C callback ownership retain");
    RgnNavigationVolumeCreateInfo volumeSettings = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    volumeSettings.bounds = {{0, 0, 0}, {8, 8, 8}};
    volumeSettings.voxel_size = 1;
    RgnNavigationVolume* volume{};
    RgnNavigationWorldCreateInfo worldSettings = RGN_NAVIGATION_WORLD_CREATE_INFO_INIT;
    RgnNavigationWorld* world{};
    RgnNavigationSnapshot* snapshot{};
    RgnNavigationSchedulerCreateInfo schedulerSettings = RGN_NAVIGATION_SCHEDULER_CREATE_INFO_INIT;
    RgnNavigationScheduler* scheduler{};
    ok &= require(
        rgn_navigation_volume_create(&volumeSettings, &volume) == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_world_create(&worldSettings, &world) == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_world_add_volume(world, volume) == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_world_capture_snapshot(world, &snapshot) == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_scheduler_create(&schedulerSettings, &scheduler)
                   == RGN_NAVIGATION_SUCCESS,
        "C queued policy fixture");
    RgnNavigationAsyncQuery query = RGN_NAVIGATION_ASYNC_QUERY_INIT;
    query.path.start = {1.5F, 1.5F, 1.5F};
    query.path.goal = {6.5F, 6.5F, 6.5F};
    query.path.custom_policy = policy;
    RgnNavigationQuery* pending{};
    owner.resume = false;
    ok &= require(rgn_navigation_scheduler_submit(scheduler, snapshot, &query, &pending)
                      == RGN_NAVIGATION_SUCCESS,
                  "C policy submission");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!owner.entered.load() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    ok &= require(owner.entered, "C policy worker did not enter callback");
    rgn_navigation_query_policy_destroy(policy);
    policy = nullptr;
    ok &= require(owner.references == 1, "queued native query must retain C callback owner");
    owner.resume = true;
    ok &= require(rgn_navigation_query_wait(pending, 10000) == RGN_NAVIGATION_SUCCESS,
                  "C queued callback completion");
    RgnNavigationPath* result{};
    ok &= require(rgn_navigation_query_get_result(pending, &result) == RGN_NAVIGATION_SUCCESS
                      && owner.calls > 0,
                  "C callbacks lost before execution");
    rgn_navigation_path_destroy(result);
    rgn_navigation_query_destroy(pending);
    rgn_navigation_scheduler_destroy(scheduler);
    rgn_navigation_snapshot_destroy(snapshot);
    rgn_navigation_world_destroy(world);
    rgn_navigation_volume_destroy(volume);
    rgn_navigation_query_policy_destroy(policy);
    ok &= require(owner.references == 0, "C callback ownership release");
    settings.release = nullptr;
    policy = nullptr;
    ok &= require(rgn_navigation_query_policy_create(&settings, &policy)
                          == RGN_NAVIGATION_INVALID_ARGUMENT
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
    bool ok = inheritedDeadlines();
    ok &= inheritedSignals();
    ok &= inheritedOwnership();
    ok &= interruptionQuotaScopes();
    ok &= domains();
#if defined(RGN_HAS_GROUND)
    ok &= policy_detour_test::run();
#endif
    ok &= cOwnership();
    ok &= detour(argc > 1 ? argv[1] : nullptr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
