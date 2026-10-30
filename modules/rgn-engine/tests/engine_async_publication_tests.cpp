#include <rgn/engine/execution/driven_step_access.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/motion/control/driven_step_origin.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/test/counted_motion_model.h>

#if defined(RGN_HAS_GROUND)
    #include <rgn/engine/streaming/ground/ground_navigation_stream.h>
    #include <rgn/navigation/ground/ground_navigation_provider.h>
    #include <rgn/world/geometry/triangle_soup.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace rgn;

bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}
bool awaitingDrivenReceipt(NavigationEngine& engine, NavigationEngineAgentHandle agent) {
    GroundVehicleMotionModel delegate;
    const auto counter = std::make_shared<test::CountedMotionModel>(delegate);
    NavigationDrivenForecast observed;
    observed.model = counter;
    std::optional<engine_detail::DrivenStepReceipt> receipt{
        engine_detail::DrivenStepReceipt{motion_detail::DrivenStepOrigin::actionPrediction, {}}};
    const auto frame =
        engine_detail::DrivenEngineAccess::drive(engine, agent, observed, .05F, receipt);
    return require(frame.state == NavigationEngineAgentState::awaitingPath && !frame.movement.valid
                       && !receipt && counter->calls() == 0,
                   "waiting request clears a prior receipt without invoking the motion model");
}

// Gate exactly one provider call. Tests release it even on watchdog failures so a regression
// reports failure rather than hanging destruction of a worker/future. No latency claim is made.
class GatedProvider final : public INavigationProvider {
public:
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{-10, -10, -10}, {10, 10, 10}};
    }
    std::uint64_t revision() const noexcept override {
        return revision_.load();
    }
    void arm() {
        std::scoped_lock lock(mutex_);
        entered_ = false;
        released_ = false;
        armed_ = true;
        ++revision_;
    }
    bool entered() const {
        std::unique_lock lock(mutex_);
        return condition_.wait_for(lock, std::chrono::seconds(5), [&] { return entered_; });
    }
    void release() const {
        std::scoped_lock lock(mutex_);
        released_ = true;
        condition_.notify_all();
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        {
            std::unique_lock lock(mutex_);
            if (armed_) {
                armed_ = false;
                entered_ = true;
                condition_.notify_all();
                condition_.wait(lock, [&] { return released_; });
            }
        }
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    std::atomic_uint64_t revision_;
    mutable std::mutex mutex_;
    mutable std::condition_variable condition_;
    mutable bool armed_{};
    mutable bool entered_{};
    mutable bool released_{};
};

bool independentUpdatesAndSupersession(bool cancel) {
    NavigationEngineSettings settings;
    settings.workerCount = 2;
    NavigationEngine engine(settings);
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto agent = engine.createAgent();
    const auto other = engine.createAgent();
    if (!region || !agent || !other || !engine.navigate(*other, {0, 0, 0}, {4, 0, 0}))
        return false;
    provider->arm();
    const auto old = engine.navigateAsync(*agent, {0, 0, 0}, {8, 0, 0});
    bool ok = require(old.valid() && provider->entered(), "worker must enter gated query");
    auto interaction = std::async(std::launch::async, [&] {
        MovementState movement;
        const auto waiting = engine.update(*agent, movement, 0.05F);
        const auto observed = engine.status(*agent);
        // The provider changed: the other agent may await recovery, but its update must return.
        static_cast<void>(engine.update(*other, movement, 0.05F));
        const bool responsive = waiting.state == NavigationEngineAgentState::awaitingPath
                                && observed.state == NavigationEngineAgentState::awaitingPath
                                && awaitingDrivenReceipt(engine, *agent);
        if (cancel)
            return responsive && engine.cancel(*agent)
                   && engine.update(*agent, movement, 0.05F).state
                          == NavigationEngineAgentState::cancelled;
        const auto replacement = engine.navigateAsync(*agent, {0, 0, 0}, {2, 0, 0});
        return responsive && replacement.valid() && replacement.waitFor(std::chrono::seconds(5))
               && replacement.result() && static_cast<bool>(*replacement.result());
    });
    ok &= require(interaction.wait_for(std::chrono::seconds(6)) == std::future_status::ready,
                  "query/fitting must not hold the Engine lock against updates or replacement");
    provider->release();
    ok &= require(interaction.get(), "concurrent Engine interaction failed");
    ok &= require(old.waitFor(std::chrono::seconds(5))
                      && old.state() == NavigationEngineRequestState::cancelled,
                  "superseded work must retire without publishing");
    const auto final = engine.status(*agent);
    ok &= require(cancel ? final.state == NavigationEngineAgentState::cancelled
                         : final.state == NavigationEngineAgentState::moving
                               && final.destination.x == 2,
                  "late completion must not overwrite the replacement or resurrect cancellation");
    return ok;
}

bool invalidationSupersedesUnpublished(bool queued) {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    NavigationEngine engine(settings);
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto blockerAgent = engine.createAgent();
    const auto target = queued ? engine.createAgent() : blockerAgent;
    if (!region || !blockerAgent || !target)
        return false;
    provider->arm();
    const auto blocker = engine.navigateAsync(*blockerAgent, {}, {8, 0, 0});
    bool ok =
        require(blocker.valid() && provider->entered(), "invalidation fixture must gate a worker");
    const auto original = queued ? engine.navigateAsync(*target, {}, {8, 0, 0}) : blocker;
    engine.notifyNavigationChanged({{100, 100, 100}, {101, 101, 101}});
    ok &= require(original.valid() && !original.ready(),
                  "changes outside all registered regions must not cancel unpublished queries");
    engine.notifyNavigationChanged({{3, -1, -1}, {5, 1, 1}});
    const auto pending = engine.update(*target, MovementState{}, 0.05F);
    ok &= require(pending.state == NavigationEngineAgentState::awaitingPath
                      && !pending.movement.valid,
                  "invalidated unpublished work must wait for a fresh query");
    ok &= awaitingDrivenReceipt(engine, *target);
    provider->release();
    ok &= require(original.waitFor(std::chrono::seconds(5))
                      && original.state() == NavigationEngineRequestState::cancelled,
                  "a queued or running pre-invalidation result must never publish");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    auto frame = engine.update(*target, MovementState{}, 0.05F);
    while (frame.state == NavigationEngineAgentState::awaitingPath
           && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
        frame = engine.update(*target, MovementState{}, 0.05F);
    }
    return require(
        ok && frame.state == NavigationEngineAgentState::moving && frame.destination.x == 8
            && engine.runtimeStats().automaticRepaths == 1,
        "invalidation must preserve the destination and automatically issue a fresh query");
}

bool automaticRecovery() {
    NavigationEngine engine;
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto agent = engine.createAgent();
    if (!region || !agent || !engine.navigate(*agent, {0, 0, 0}, {8, 0, 0}))
        return false;
    provider->arm();
    MovementState movement;
    static_cast<void>(engine.update(*agent, movement, 0.05F));
    auto dispatch =
        std::async(std::launch::async, [&] { return engine.update(*agent, movement, 0.05F); });
    bool ok = require(dispatch.wait_for(std::chrono::seconds(2)) == std::future_status::ready,
                      "automatic recovery must dispatch, not execute search inside update");
    if (!ok) {
        provider->release();
        static_cast<void>(dispatch.get());
        return false;
    }
    ok &= require(dispatch.get().state == NavigationEngineAgentState::awaitingPath
                      && provider->entered(),
                  "automatic recovery must run in the scheduler");
    auto poll =
        std::async(std::launch::async, [&] { return engine.update(*agent, movement, 0.05F); });
    ok &= require(poll.wait_for(std::chrono::seconds(2)) == std::future_status::ready,
                  "following frames must not wait behind the recovery worker");
    provider->release();
    ok &= require(poll.get().state == NavigationEngineAgentState::awaitingPath,
                  "no movement may be emitted while recovery is pending");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    auto frame = engine.update(*agent, movement, 0.05F);
    while (frame.state == NavigationEngineAgentState::awaitingPath
           && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
        frame = engine.update(*agent, movement, 0.05F);
    }
    return require(ok && frame.state == NavigationEngineAgentState::moving
                       && engine.runtimeStats().automaticRepaths == 1,
                   "one asynchronous recovery must install the current plan");
}

bool boundedQueueRecovery() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    settings.maximumQueuedJobs = 1;
    NavigationEngine engine(settings);
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto busy = engine.createAgent();
    const auto queued = engine.createAgent();
    const auto recovering = engine.createAgent();
    if (!region || !busy || !queued || !recovering
        || !engine.navigate(*recovering, {0, 0, 0}, {6, 0, 0}))
        return false;
    provider->arm();
    const auto running = engine.navigateAsync(*busy, {0, 0, 0}, {8, 0, 0});
    bool ok = require(running.valid() && provider->entered(), "queue fixture must occupy worker");
    const auto pending = engine.navigateAsync(*queued, {0, 0, 0}, {4, 0, 0});
    MovementState movement;
    auto attempt = std::async(std::launch::async, [&] {
        static_cast<void>(engine.update(*recovering, movement, 0.05F));
        return engine.update(*recovering, movement, 0.05F);
    });
    ok &= require(attempt.wait_for(std::chrono::seconds(2)) == std::future_status::ready,
                  "full queue must not run a synchronous recovery fallback");
    // Cancel the queued task through its public request handle (not Engine.cancel).
    ok &= require(pending.valid() && pending.cancel(), "queued cancellation must be accepted");
    provider->release();
    ok &= require(attempt.get().state == NavigationEngineAgentState::awaitingPath,
                  "full queue must retain recovery intent");
    ok &= require(running.waitFor(std::chrono::seconds(5)), "occupied worker must finish");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    auto frame = engine.update(*recovering, movement, 0.05F);
    while (frame.state == NavigationEngineAgentState::awaitingPath
           && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
        frame = engine.update(*recovering, movement, 0.05F);
    }
    return require(ok && frame.state == NavigationEngineAgentState::moving
                       && engine.runtimeStats().automaticRepaths == 1
                       && engine.update(*queued, movement, 0.05F).state
                              == NavigationEngineAgentState::cancelled,
                   "capacity recovery must retry once admitted, without reviving a queued cancel");
}

bool replacementAtCapacity(bool multiple) {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    settings.maximumQueuedJobs = 1;
    NavigationEngine engine(settings);
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto agent = engine.createAgent(), other = engine.createAgent();
    if (!region || !agent || !other)
        return false;
    provider->arm();
    const auto original = engine.navigateAsync(*agent, {0, 0, 0}, {8, 0, 0});
    bool ok =
        require(original.valid() && provider->entered(), "replacement fixture must gate old query");
    const auto queued = engine.navigateAsync(*other, {0, 0, 0}, {4, 0, 0});
    try {
        const std::array<Vec3, 2> goals{{{2, 0, 0}, {3, 0, 0}}};
        const auto refused = multiple ? engine.navigateThroughAsync(*agent, {0, 0, 0}, goals)
                                      : engine.navigateAsync(*agent, {0, 0, 0}, goals.front());
        ok &= require(queued.valid() && !refused.valid() && engine.status(*agent).destination.x == 8
                          && engine.runtimeStats().submittedJobs == 2,
                      "queue refusal must preserve the old request and its destination");
    } catch (...) {
        provider->release();
        throw;
    }
    provider->release();
    return require(ok && original.waitFor(std::chrono::seconds(5))
                       && original.state() == NavigationEngineRequestState::succeeded
                       && queued.waitFor(std::chrono::seconds(5)),
                   "refused replacement must not cancel the previously accepted query");
}

bool replacementAllocationFailures(bool multiple) {
    std::size_t failures = 0;
    for (std::size_t ordinal = 0; ordinal < 16; ++ordinal) {
        NavigationEngine engine;
        const auto region = engine.registerProvider(std::make_shared<GatedProvider>());
        const auto agent = engine.createAgent();
        const std::array<Vec3, 2> original{{{1, 0, 0}, {8, 0, 0}}};
        const std::array<Vec3, 2> goals{{{2, 0, 0}, {3, 0, 0}}};
        if (!region || !agent || !engine.navigateThrough(*agent, {0, 0, 0}, original))
            return false;
        NavigationEngineRequest replacement;
        bool threw = false;
        allocation_failure::arm(ordinal);
        try {
            replacement = multiple ? engine.navigateThroughAsync(*agent, {0, 0, 0}, goals)
                                   : engine.navigateAsync(*agent, {0, 0, 0}, goals.front());
        } catch (const std::bad_alloc&) {
            threw = true;
        }
        const bool injected = allocation_failure::disarm();
        if (!require(injected == threw && (!threw || !replacement.valid()),
                     "allocation refusal must not return a published replacement"))
            return false;
        if (!injected)
            continue;
        ++failures;
        engine.notifyNavigationChanged({{-1, -1, -1}, {9, 1, 1}});
        MovementState movement;
        auto frame = engine.update(*agent, movement, 0.05F);
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (frame.state == NavigationEngineAgentState::awaitingPath
               && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::yield();
            frame = engine.update(*agent, movement, 0.05F);
        }
        if (!require(frame.state == NavigationEngineAgentState::moving && frame.destination.x == 1,
                     "allocation failure must preserve the old destination through recovery"))
            return false;
        movement.position = original.front();
        frame = engine.update(*agent, movement, 0.05F);
        if (!require(frame.state == NavigationEngineAgentState::awaitingPath
                         && frame.destination.x == 8,
                     "allocation refusal must preserve the remaining waypoint queue"))
            return false;
    }
    std::cout << "replacement multiple=" << multiple << " failures=" << failures << '\n';
    return require(failures >= 4, "replacement sweep must cover multiple preparation allocations");
}

bool refusedSynchronousReplacement(bool multiple) {
    NavigationEngine engine;
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto agent = engine.createAgent();
    if (!region || !agent)
        return false;
    provider->arm();
    const auto original = engine.navigateAsync(*agent, {}, {8, 0, 0});
    bool ok = require(original.valid() && provider->entered(), "sync fixture must gate old query");
    const std::array<Vec3, 2> goals{{{2, 0, 0}, {3, 0, 0}}};
    bool threw = false;
    allocation_failure::arm(0);
    try {
        if (multiple)
            static_cast<void>(engine.navigateThrough(*agent, {}, goals));
        else
            static_cast<void>(engine.navigate(*agent, {}, goals.front()));
    } catch (const std::bad_alloc&) {
        threw = true;
    } catch (...) {
        static_cast<void>(allocation_failure::disarm());
        provider->release();
        throw;
    }
    const bool injected = allocation_failure::disarm();
    provider->release();
    ok &= require(injected && threw && original.waitFor(std::chrono::seconds(5))
                      && original.state() == NavigationEngineRequestState::succeeded
                      && engine.status(*agent).destination.x == 8,
                  "refused synchronous replacement must not cancel previously accepted work");
    return ok;
}

bool cancelledAgentDoesNotRecover(bool all) {
    NavigationEngine engine;
    const auto provider = std::make_shared<GatedProvider>();
    const auto region = engine.registerProvider(provider);
    const auto agent = engine.createAgent();
    const std::array<Vec3, 2> destinations{{{8, 0, 0}, {4, 0, 0}}};
    if (!region || !agent || !engine.navigateThrough(*agent, {0, 0, 0}, destinations))
        return false;
    if (all)
        engine.cancelAll();
    else if (!engine.cancel(*agent))
        return false;
    engine.notifyNavigationChanged({{0, -1, -1}, {8, 1, 1}});
    MovementState movement;
    const auto first = engine.update(*agent, movement, 0.05F);
    const auto second = engine.update(*agent, movement, 0.05F);
    return require(first.state == NavigationEngineAgentState::cancelled
                       && second.state == NavigationEngineAgentState::cancelled
                       && engine.runtimeStats().automaticRepaths == 0,
                   "world invalidation must not resurrect a cancelled destination queue");
}

#if defined(RGN_HAS_GROUND)
bool waitForMaintenance(NavigationEngine& engine) {
    const auto submitted = engine.runtimeStats().submittedJobs;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    do {
        const auto stats = engine.runtimeStats();
        if (stats.completedJobs >= submitted && stats.queuedJobs == 0 && stats.runningJobs == 0)
            return true;
        std::this_thread::yield();
    } while (std::chrono::steady_clock::now() < deadline);
    return require(false, "Ground maintenance did not finish before watchdog");
}

bool rejectedGroundMaintenanceIsRetried() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    NavigationEngine engine(settings);
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings streaming;
    streaming.tileSize = 32;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    streaming.maximumInputTriangles = floor.triangles().size();
    const auto ground = engine.buildGroundStream(floor, bounds, build, streaming);
    const auto agent = engine.createAgent();
    if (!ground || !agent || !engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}))
        return require(false, "retry fixture must initially admit a crossing route");
    const auto before = engine.groundStreamState(ground.region);
    const NavigationTemporaryObstacleObservation observation{
        1, {{14, -1, 0}, {18, 33, 3}}, 0, settings.temporaryObstacles.stationarySeconds};
    if (engine.observeTemporaryObstacle(observation) != NavigationTemporaryObstacleState::integrated
        || !waitForMaintenance(engine))
        return false;
    const auto rejected = engine.groundStreamState(ground.region);
    bool ok = require(before && rejected && rejected->revision == before->revision,
                      "refused obstacle capture must retain the previous Ground generation");
    const auto submitted = engine.runtimeStats().submittedJobs;
    static_cast<void>(engine.observeTemporaryObstacle(observation));
    if (!waitForMaintenance(engine))
        return false;
    ok &= require(engine.runtimeStats().submittedJobs == submitted + 1,
                  "unchanged observation must retry a refused Ground rebuild once");
    const auto afterRetry = engine.runtimeStats().submittedJobs;
    engine.notifyNavigationChanged({{100, 100, 0}, {101, 101, 1}});
    if (!waitForMaintenance(engine))
        return false;
    ok &= require(engine.runtimeStats().submittedJobs == afterRetry + 1,
                  "invalidation must retry retained dirty work even outside the new bounds");
    streaming.maximumInputTriangles = 64;
    if (!engine.synchronizeGroundStream(ground.region, floor, bounds, build, streaming)
        || !waitForMaintenance(engine))
        return false;
    const auto rebuilt = engine.groundStreamState(ground.region);
    NavigationRequestSettings query;
    query.pathfinding.search.allowPartial = false;
    const auto blocked = engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}, query);
    ok &= require(rebuilt && before && rebuilt->revision > before->revision && !blocked
                      && blocked.pathStatus == PathStatus::noPath,
                  "restoring capture budget must publish the retained wall and block the route");
    const auto settled = engine.runtimeStats().submittedJobs;
    static_cast<void>(engine.observeTemporaryObstacle(observation));
    engine.notifyNavigationChanged(bounds);
    ok &= require(waitForMaintenance(engine) && engine.runtimeStats().submittedJobs == settled,
                  "successful maintenance must clear dirty work and stay idle when unchanged");
    ok &= require(engine.removeTemporaryObstacle(observation.id) && waitForMaintenance(engine)
                      && static_cast<bool>(engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}, query)),
                  "removing the obstacle must restore the crossing route");
    return ok;
}

bool groundSynchronizationPreservesObstacles() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    NavigationEngine engine(settings);
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings streaming;
    streaming.tileSize = 32;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    const auto ground = engine.buildGroundStream(floor, bounds, build, streaming);
    const auto agent = engine.createAgent();
    if (!ground || !agent)
        return false;
    NavigationRequestSettings query;
    query.pathfinding.search.allowPartial = false;
    const auto blocked = [&] {
        const auto forward = engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}, query);
        const auto reverse = engine.navigate(*agent, {29, 16, 0}, {3, 16, 0}, query);
        return !forward && forward.pathStatus == PathStatus::noPath && !reverse
               && reverse.pathStatus == PathStatus::noPath;
    };
    static_cast<void>(engine.observeTemporaryObstacle(
        {1, {{14, -1, 0}, {18, 33, 3}}, 0, settings.temporaryObstacles.stationarySeconds}));
    if (!waitForMaintenance(engine) || !blocked())
        return require(false, "integrated wall must initially block both directions");
    const auto previous = engine.groundStreamState(ground.region);
    if (!engine.synchronizeGroundStream(ground.region, floor, bounds, build, streaming)
        || !waitForMaintenance(engine))
        return false;
    bool ok = require(blocked(), "source synchronization must preserve the integrated wall");
    const auto unchanged = engine.groundStreamState(ground.region);
    ok &= require(previous && unchanged && previous->revision == unchanged->revision,
                  "unchanged source plus obstacles must reuse the published generation");
    const TriangleSoup raisedFloor({{{0, 0, 0.5F}, {32, 32, 0.5F}, {0, 32, 0.5F}},
                                    {{0, 0, 0.5F}, {32, 0, 0.5F}, {32, 32, 0.5F}}});
    if (!engine.synchronizeGroundStream(ground.region, raisedFloor, bounds, build, streaming)
        || !waitForMaintenance(engine))
        return false;
    ok &= require(blocked(), "edited source must retain the wall in the same publication");
    const auto edited = engine.groundStreamState(ground.region);
    streaming.maximumInputTriangles = 2;
    const auto refused =
        engine.synchronizeGroundStream(ground.region, floor, bounds, build, streaming);
    ok &=
        require(!refused && refused.status == GroundStreamingStatus::budgetExceeded && blocked(),
                "capture budget must include obstacles and preserve the blocked route on refusal");
    const auto afterRefusal = engine.groundStreamState(ground.region);
    ok &= require(edited && afterRefusal && afterRefusal->revision == edited->revision,
                  "refused combined capture must keep the previous generation");
    static_cast<void>(engine.observeTemporaryObstacle({1, {{10, -1, 0}, {14, 33, 3}}, 0, 0}));
    ok &= require(
        waitForMaintenance(engine) && blocked()
            && static_cast<bool>(engine.navigate(*agent, {17, 16, 0.5F}, {29, 16, 0.5F}, query)),
        "movement after refused synchronization must use prior settings and remove the old wall");
    // Removal must use the original source and the last successful settings, without baked ghosts.
    ok &= require(engine.removeTemporaryObstacle(1) && waitForMaintenance(engine)
                      && static_cast<bool>(engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}, query))
                      && static_cast<bool>(engine.navigate(*agent, {29, 16, 0}, {3, 16, 0}, query)),
                  "removal after source synchronization must restore both crossing routes");
    const auto restored = engine.navigate(*agent, {3, 16, 0.5F}, {29, 16, 0.5F}, query);
    const auto route = engine.route(*agent);
    ok &= require(restored && route && !route->path.points.empty()
                      && route->path.points.front().position.z >= 0.5F,
                  "maintenance must retain the accepted raised source after a refused replacement");
    return ok;
}

bool groundRegistrationIncludesExistingObstacles(bool lod) {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    NavigationEngine engine(settings);
    const TriangleSoup floor(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const Aabb bounds{{0, 0, -1}, {32, 32, 4}};
    std::array<NavigationGroundLodLevel, 2> levels;
    for (auto& level : levels) {
        level.ground.maximumGeneratedLinks = 0;
        level.streaming.tileSize = 32;
        level.streaming.coarseCellScale = 1;
        level.streaming.asynchronousRefinement = false;
        level.streaming.maximumInputTriangles = 64;
    }
    levels[1].ground.cellSize = levels[0].ground.cellSize * 2;
    const auto observation = NavigationTemporaryObstacleObservation{
        1, {{14, -1, 0}, {18, 33, 3}}, 0, settings.temporaryObstacles.stationarySeconds};
    if (engine.observeTemporaryObstacle(observation)
        != NavigationTemporaryObstacleState::integrated)
        return false;
    // Keep an unrelated region alive while a newly loaded stream/LOD batch is refused.
    const TriangleSoup distant(
        {{{64, 0, 0}, {96, 32, 0}, {64, 32, 0}}, {{64, 0, 0}, {96, 0, 0}, {96, 32, 0}}});
    const auto existing = engine.buildGroundStream(
        distant, {{64, 0, -1}, {96, 32, 4}}, levels[0].ground, levels[0].streaming);
    if (!existing)
        return false;
    const auto existingState = engine.groundStreamState(existing.region);
    const auto retained = engine.runtimeStats().retainedPayloadBytes;
    bool refused{};
    if (lod) {
        levels[1].streaming.maximumInputTriangles = 2;
        const auto result = engine.buildGroundLod(floor, bounds, levels);
        refused = !result && result.status == NavigationEngineStatus::budgetExceeded
                  && result.stage == NavigationGroundLodStage::build && result.failedLevel == 1
                  && result.regions.empty() && result.updates.size() == 2 && result.updates[0]
                  && result.updates[1].status == GroundStreamingStatus::budgetExceeded;
    } else {
        levels[0].streaming.maximumInputTriangles = 2;
        GroundStreamingUpdate update;
        const auto result =
            engine.buildGroundStream(floor, bounds, levels[0].ground, levels[0].streaming, &update);
        refused = !result && result.status == NavigationEngineStatus::budgetExceeded
                  && update.status == GroundStreamingStatus::budgetExceeded;
    }
    const auto preserved = engine.groundStreamState(existing.region);
    if (!require(refused && engine.regionCount() == 1 && existingState && preserved
                     && preserved->revision == existingState->revision
                     && engine.runtimeStats().retainedPayloadBytes == retained,
                 "new Ground region/LOD must admit existing obstacles before atomic publication"))
        return false;
    for (auto& level : levels)
        level.streaming.maximumInputTriangles = 64;
    if (lod) {
        const auto result = engine.buildGroundLod(floor, bounds, levels);
        if (!require(result && result.regions.size() == 2 && result.updates.size() == 2
                         && result.updates[0].inputTriangleCount == 14
                         && result.updates[1].inputTriangleCount == 14,
                     "each new LOD must capture the source and existing wall together"))
            return false;
    } else {
        GroundStreamingUpdate update;
        if (!require(engine.buildGroundStream(
                         floor, bounds, levels[0].ground, levels[0].streaming, &update)
                         && update.inputTriangleCount == 14,
                     "new stream must capture the source and existing wall together"))
            return false;
    }
    const auto agent = engine.createAgent();
    if (!agent)
        return false;
    NavigationRequestSettings query;
    query.pathfinding.search.allowPartial = false;
    const auto forward = engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}, query);
    const auto reverse = engine.navigate(*agent, {29, 16, 0}, {3, 16, 0}, query);
    bool ok = require(
        !forward && forward.pathStatus == PathStatus::noPath && !reverse
            && reverse.pathStatus == PathStatus::noPath && engine.runtimeStats().submittedJobs == 0,
        "existing wall must block newly loaded regions immediately without maintenance");
    ok &= require(
        engine.removeTemporaryObstacle(1) && waitForMaintenance(engine)
            && static_cast<bool>(engine.navigate(*agent, {3, 16, 0}, {29, 16, 0}, query))
            && static_cast<bool>(engine.navigate(*agent, {29, 16, 0}, {3, 16, 0}, query)),
        "removing a preexisting obstacle must reopen newly loaded regions in both directions");
    return ok;
}

bool paddedGroundObstacleAtBoundary(bool beforeLoad, bool swapAxes, float sign) {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    settings.temporaryObstacles.geometryPadding = 4;
    NavigationEngine engine(settings);
    const auto point = [&](float x, float y, float z) {
        return swapAxes ? Vec3{sign * y, x, z} : Vec3{x, sign * y, z};
    };
    const auto box = [&](Vec3 first, Vec3 second) {
        return Aabb{{std::min(first.x, second.x), std::min(first.y, second.y), first.z},
                    {std::max(first.x, second.x), std::max(first.y, second.y), second.z}};
    };
    // Reflection changes winding; keep upward-facing source triangles in all four orientations.
    const auto a = point(0, 28, 0), b = point(32, 28, 0);
    const auto c = point(32, 32, 0), d = point(0, 32, 0);
    const bool reverseWinding = swapAxes != (sign < 0);
    const TriangleSoup floor(reverseWinding ? std::vector<Triangle>{{a, c, b}, {a, d, c}}
                                            : std::vector<Triangle>{{a, b, c}, {a, c, d}});
    const Aabb bounds = box(point(0, 0, -1), point(32, 32, 4));
    NavigationTemporaryObstacleObservation obstacle{1,
                                                    box(point(14, 32.25F, 0), point(18, 34, 3)),
                                                    0,
                                                    settings.temporaryObstacles.stationarySeconds};
    if (!require(!bounds.intersects(obstacle.bounds),
                 "fixture raw obstacle must be outside Ground"))
        return false;
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings streaming;
    streaming.tileSize = 32;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    if (beforeLoad)
        static_cast<void>(engine.observeTemporaryObstacle(obstacle));
    const auto ground = engine.buildGroundStream(floor, bounds, build, streaming);
    const auto agent = engine.createAgent();
    if (!ground || !agent)
        return false;
    NavigationRequestSettings query;
    query.pathfinding.search.allowPartial = false;
    const auto start = point(3, 30, 0), goal = point(29, 30, 0);
    const auto crosses = [&] {
        return engine.navigate(*agent, start, goal, query)
               && engine.navigate(*agent, goal, start, query);
    };
    const auto blocked = [&] {
        const auto forward = engine.navigate(*agent, start, goal, query);
        const auto backward = engine.navigate(*agent, goal, start, query);
        return !forward && forward.pathStatus == PathStatus::noPath && !backward
               && backward.pathStatus == PathStatus::noPath;
    };
    if (!beforeLoad) {
        if (!require(crosses(), "boundary lane must initially be traversable"))
            return false;
        static_cast<void>(engine.observeTemporaryObstacle(obstacle));
    }
    bool ok = require(waitForMaintenance(engine) && blocked(),
                      "padding alone must block Ground across the region boundary");
    ok &= require(engine.synchronizeGroundStream(ground.region, floor, bounds, build, streaming)
                      && blocked(),
                  "source synchronization must retain boundary padding");
    const auto original = obstacle.bounds;
    obstacle.bounds = box(point(50, 32.25F, 0), point(54, 34, 3));
    static_cast<void>(engine.observeTemporaryObstacle(obstacle));
    ok &= require(waitForMaintenance(engine) && crosses(),
                  "moving outside must clear the old padded footprint");
    obstacle.bounds = original;
    static_cast<void>(engine.observeTemporaryObstacle(obstacle));
    ok &= require(waitForMaintenance(engine) && blocked(),
                  "moving back must rebuild the padded footprint");
    ok &= require(engine.removeTemporaryObstacle(1) && waitForMaintenance(engine) && crosses(),
                  "removal must invalidate and clear the padded footprint");
    return ok;
}

bool partialGroundMaintenanceKeepsDirty() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    NavigationEngine engine(settings);
    GroundBuildSettings build;
    build.maximumGeneratedLinks = 0;
    GroundStreamingSettings streaming;
    streaming.tileSize = 32;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    std::array<NavigationRegionHandle, 2> regions;
    std::array<std::uint64_t, 2> revisions;
    const TriangleSoup first(
        {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}}, {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}});
    const TriangleSoup second(
        {{{64, 0, 0}, {96, 32, 0}, {64, 32, 0}}, {{64, 0, 0}, {96, 0, 0}, {96, 32, 0}}});
    for (std::size_t index = 0; index < regions.size(); ++index) {
        const float offset = index == 0 ? 0.0F : 64.0F;
        streaming.maximumInputTriangles = index == 0 ? 2 : 64;
        const auto region = engine.buildGroundStream(
            index == 0 ? first : second, {{offset, 0, -1}, {offset + 32, 32, 4}}, build, streaming);
        if (!region)
            return false;
        regions[index] = region.region;
        const auto state = engine.groundStreamState(region.region);
        if (!state)
            return false;
        revisions[index] = state->revision;
    }
    const NavigationTemporaryObstacleObservation obstacle{
        9, {{14, -1, 0}, {82, 33, 3}}, 0, settings.temporaryObstacles.stationarySeconds};
    static_cast<void>(engine.observeTemporaryObstacle(obstacle));
    if (!waitForMaintenance(engine))
        return false;
    const auto failed = engine.groundStreamState(regions[0]);
    const auto succeeded = engine.groundStreamState(regions[1]);
    bool ok = require(failed && succeeded && failed->revision == revisions[0]
                          && succeeded->revision > revisions[1],
                      "one refused region must not prevent publishing another affected region");
    streaming.maximumInputTriangles = 64;
    if (!engine.synchronizeGroundStream(
            regions[0], first, {{0, 0, -1}, {32, 32, 4}}, build, streaming)
        || !waitForMaintenance(engine))
        return false;
    const auto recovered = engine.groundStreamState(regions[0]);
    const auto reused = engine.groundStreamState(regions[1]);
    return require(
        ok && recovered && reused && succeeded && recovered->revision > revisions[0]
            && reused->revision == succeeded->revision,
        "partial retry must recover the failed region and reuse unchanged successful geometry");
}

bool cancellationPreservesWorldMaintenance() {
    NavigationEngineSettings settings;
    settings.workerCount = 1;
    NavigationEngine engine(settings);
    const auto provider = std::make_shared<GatedProvider>();
    const auto providerRegion = engine.registerProvider(provider);
    const auto agent = engine.createAgent();
    const TriangleSoup floor({{{100, 100, 0}, {132, 132, 0}, {100, 132, 0}},
                              {{100, 100, 0}, {132, 100, 0}, {132, 132, 0}}});
    GroundStreamingSettings streaming;
    streaming.tileSize = 32;
    streaming.coarseCellScale = 1;
    streaming.asynchronousRefinement = false;
    const auto ground = engine.buildGroundStream(
        floor, {{100, 100, -1}, {132, 132, 4}}, GroundBuildSettings{}, streaming);
    if (!providerRegion || !agent || !ground)
        return require(false, "maintenance fixture must build its independent Ground region");
    const auto before = engine.groundStreamState(ground.region);
    provider->arm();
    const auto request = engine.navigateAsync(*agent, {0, 0, 0}, {8, 0, 0});
    bool ok =
        require(request.valid() && provider->entered(), "maintenance fixture must gate worker");
    try {
        const auto obstacle = engine.observeTemporaryObstacle(
            {1, {{110, 110, 0}, {114, 114, 3}}, 0, settings.temporaryObstacles.stationarySeconds});
        ok &= require(obstacle == NavigationTemporaryObstacleState::integrated
                          && engine.runtimeStats().queuedJobs == 1,
                      "temporary obstacle must queue one rebuild behind the running query");
        static_cast<void>(
            engine.observeTemporaryObstacle({1, {{110, 110, 0}, {114, 114, 3}}, 0, 0}));
        engine.notifyNavigationChanged({{110, 110, 0}, {114, 114, 3}});
        ok &= require(engine.runtimeStats().queuedJobs == 1,
                      "repeated observations and invalidations must coalesce queued maintenance");
        engine.cancelAll();
        ok &= require(engine.runtimeStats().queuedJobs == 1,
                      "cancelAll must stop agent requests without discarding world maintenance");
    } catch (...) {
        provider->release();
        throw;
    }
    provider->release();
    ok &= require(request.waitFor(std::chrono::seconds(5))
                      && request.state() == NavigationEngineRequestState::cancelled,
                  "running agent request must still be cancelled");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    auto after = engine.groundStreamState(ground.region);
    while (before && after && after->revision == before->revision
           && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
        after = engine.groundStreamState(ground.region);
    }
    return require(ok && before && after && after->revision > before->revision,
                   "cancelled navigation must not prevent publishing the obstacle into Ground");
}
#endif
} // namespace

int main() {
    bool ok = independentUpdatesAndSupersession(false);
    ok &= independentUpdatesAndSupersession(true);
    ok &= invalidationSupersedesUnpublished(false);
    ok &= invalidationSupersedesUnpublished(true);
    ok &= automaticRecovery();
    ok &= boundedQueueRecovery();
    ok &= replacementAtCapacity(false);
    ok &= replacementAtCapacity(true);
    ok &= replacementAllocationFailures(false);
    ok &= replacementAllocationFailures(true);
    ok &= refusedSynchronousReplacement(false);
    ok &= refusedSynchronousReplacement(true);
    ok &= cancelledAgentDoesNotRecover(false);
    ok &= cancelledAgentDoesNotRecover(true);
#if defined(RGN_HAS_GROUND)
    ok &= cancellationPreservesWorldMaintenance();
    ok &= rejectedGroundMaintenanceIsRetried();
    ok &= groundSynchronizationPreservesObstacles();
    ok &= groundRegistrationIncludesExistingObstacles(false);
    ok &= groundRegistrationIncludesExistingObstacles(true);
    for (bool beforeLoad : {false, true})
        for (bool swapAxes : {false, true})
            for (float sign : {-1.0F, 1.0F})
                ok &= paddedGroundObstacleAtBoundary(beforeLoad, swapAxes, sign);
    ok &= partialGroundMaintenanceKeepsDirty();
#endif
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
