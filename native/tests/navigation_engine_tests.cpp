#include <beyond_the_stars/engine/configuration/navigation_agent_setup.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/test/navigation_retention_test.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <new>
#include <thread>
#include <utility>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class BoxProvider final : public beyond_the_stars::INavigationProvider {
public:
    explicit BoxProvider(beyond_the_stars::Aabb bounds) : bounds_(bounds) {}

    [[nodiscard]] beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    [[nodiscard]] bool valid() const noexcept override {
        return bounds_.valid();
    }
    [[nodiscard]] beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    [[nodiscard]] beyond_the_stars::PathResult
    findPath(beyond_the_stars::Vec3 start,
             beyond_the_stars::Vec3 goal,
             const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        if (!bounds_.contains(start, 1.0e-4F) || !bounds_.contains(goal, 1.0e-4F))
            return {PathStatus::noPath, {}, "outside provider"};
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }

private:
    beyond_the_stars::Aabb bounds_;
};

class LinkCollision final : public beyond_the_stars::TrajectoryConstraint {
public:
    mutable int sweeps{};
    bool blocked{};
    mutable std::function<void()> duringSweep;
    beyond_the_stars::TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(beyond_the_stars::Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(beyond_the_stars::Vec3, beyond_the_stars::Vec3, float) const override {
        ++sweeps;
        if (duringSweep) {
            auto mutation = std::move(duringSweep);
            mutation();
        }
        return !blocked;
    }
};

bool observationOnly(const char* evidence) {
    using namespace beyond_the_stars;
    NavigationEngine engine;
    const auto region =
        engine.registerProvider(std::make_shared<BoxProvider>(Aabb{{-20, -20, -20}, {20, 20, 20}}));
    const auto agent = engine.agent(
        [](NavigationAgentSetup& a) { a.noLocomotion().replanOnDeviation(0.5F, 0.25F); });
    if (!region || !agent)
        return false;
    bool ok = require(engine.navigate(*agent, {0, 0, 0}, {10, 0, 0}).status
                          == NavigationEngineStatus::success,
                      "observer must plan even without a provider motion constraint");
    ok &= require(engine.route(*agent).has_value() && !engine.motionPlan(*agent),
                  "observer retains a route without an executable motion plan");
    std::ofstream csv;
    if (evidence) {
        csv.open(evidence);
        csv << "route,x,y,z\n";
        const auto initial = engine.route(*agent);
        if (!csv || !initial)
            return false;
        for (const auto& point : initial->path.points)
            csv << "initial," << point.position.x << ',' << point.position.y << ','
                << point.position.z << '\n';
    }
    MovementState state;
    for (int i = 0; i < 100; ++i) {
        const auto frame = engine.update(*agent, state, 0.1F);
        ok &= require(frame.state == NavigationEngineAgentState::moving && !frame.movement.valid
                          && frame.movement.desiredSpeed == 0
                          && frame.movement.desiredVelocity == Vec3{} && !frame.traversal
                          && !engine.pendingAction(*agent)
                          && frame.progress.status == NavigationProgressStatus::progressing,
                      "stationary observer must emit no locomotion, action or false stall");
    }
    state.position = {5, 0, 0};
    const auto advanced = engine.update(*agent, state, 0.1F);
    ok &= require(advanced.progress.referenceRemainingDistance <= 5.01F,
                  "host positions advance progress");
    state.position = {5, 3, 0};
    auto frame = engine.update(*agent, state, 0.1F);
    ok &= require(frame.state == NavigationEngineAgentState::awaitingPath && !frame.movement.valid,
                  "off-route host movement requests asynchronous recovery");
    const auto oldRequest = frame.request;
    for (int i = 0; i < 1000; ++i) {
        frame = engine.update(*agent, state, 0.01F);
        if (frame.state != NavigationEngineAgentState::awaitingPath)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    const auto replaced = engine.route(*agent);
    ok &= require(frame.state == NavigationEngineAgentState::moving && frame.request != oldRequest
                      && replaced && replaced->path.points.front().position == state.position
                      && replaced->path.points.back().position == Vec3{10, 0, 0},
                  "deviation replan starts at the observed position and preserves destination");
    if (csv && replaced) {
        for (const auto& point : replaced->path.points)
            csv << "replanned," << point.position.x << ',' << point.position.y << ','
                << point.position.z << '\n';
        csv << "host,0,0,0\nhost,5,0,0\nhost,5,3,0\n";
    }
    state.position = {10, 0, 0};
    frame = engine.update(*agent, state, 0.1F);
    ok &= require(frame.state == NavigationEngineAgentState::succeeded && !frame.movement.valid,
                  "arrival is observed, never executed");
    ok &= require(static_cast<bool>(engine.navigate(*agent, {0, 0, 0}, {10, 0, 0})),
                  "observer replacement accepted");
    state.position = {0, 3, 0};
    frame = engine.update(*agent, state, .1F);
    ok &= require(frame.state == NavigationEngineAgentState::moving,
                  "deviation recovery respects its interval");
    engine.notifyNavigationChanged({{4, -1, -1}, {6, 1, 1}});
    for (int i = 0; i < 1000; ++i) {
        frame = engine.update(*agent, state, .01F);
        if (frame.state != NavigationEngineAgentState::awaitingPath)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    const auto fresh = engine.route(*agent);
    ok &= require(
        frame.state == NavigationEngineAgentState::moving && fresh
            && fresh->path.points.front().position == state.position,
        "world invalidation preserves observation mode and replans from current host position");
    const std::array<Vec3, 2> destinations{{{5, 0, 0}, {10, 0, 0}}};
    ok &= require(static_cast<bool>(engine.navigateThrough(*agent, {0, 0, 0}, destinations)),
                  "observer waypoint queue accepted");
    state.position = {5, 0, 0};
    frame = engine.update(*agent, state, .1F);
    ok &= require(frame.state == NavigationEngineAgentState::awaitingPath
                      && frame.destination == Vec3{10, 0, 0},
                  "observed arrival advances destination queue");
    ok &= require(engine.cancel(*agent), "observer cancellation must remain supported");
    ok &= require(engine.update(*agent, state, .1F).state == NavigationEngineAgentState::cancelled,
                  "cancelled observation must not replan");
    ok &= require(static_cast<bool>(engine.navigate(*agent, {0, 0, 0}, {10, 0, 0})),
                  "prepare deviation cancellation");
    state.position = {0, 3, 0};
    ok &=
        require(engine.update(*agent, state, .3F).state == NavigationEngineAgentState::awaitingPath,
                "prepare a pending deviation signal before cancelling");
    ok &= require(engine.cancel(*agent) && engine.appendDestination(*agent, {10, 0, 0}),
                  "cancelled agent can retain a new queued destination");
    ok &= require(
        engine.update(*agent, state, .1F).state == NavigationEngineAgentState::cancelled,
        "a cancelled deviation signal must not resurrect navigation when appending a destination");
    return ok;
}

bool observationActions() {
    using namespace beyond_the_stars;
    NavigationEngine engine;
    auto left = engine.registerProvider(std::make_shared<BoxProvider>(Aabb{{0, 0, 0}, {2, 2, 2}}));
    auto right = engine.registerProvider(std::make_shared<BoxProvider>(Aabb{{4, 0, 0}, {6, 2, 2}}));
    if (!left || !right)
        return false;
    const auto action = NavAction::fromName("test.observed-teleport");
    NavigationConnection link;
    link.from = left.region;
    link.to = right.region;
    link.entry = {1, 1, 1};
    link.exit = {5, 1, 1};
    link.action = action;
    int factories = 0;
    NavigationActionRegistration registration;
    registration.factory = [&]() -> std::unique_ptr<INavigationActionHandler> {
        ++factories;
        return {};
    };
    if (!engine.connectRegions(link) || !engine.registerTraversalAction(action, registration))
        return false;
    auto observer =
        engine.agent([&](NavigationAgentSetup& a) { a.noLocomotion().actions({action}); });
    auto forbidden = engine.agent([](NavigationAgentSetup& a) { a.noLocomotion(); });
    if (!observer || !forbidden)
        return false;
    bool ok = require(!engine.navigate(*forbidden, link.entry, link.exit),
                      "observation preserves action permissions");
    ok &= require(static_cast<bool>(engine.navigate(*observer, link.entry, link.exit)),
                  "observer plans permitted actions");
    const auto route = engine.route(*observer);
    ok &= require(route && route->transitionCount == 1, "observation retains link metadata");
    MovementState state;
    state.position = link.entry;
    auto frame = engine.update(*observer, state, .1F);
    ok &= require(!frame.traversal && !engine.pendingAction(*observer),
                  "no external action is engaged");
    state.position = link.exit;
    frame = engine.update(*observer, state, .1F);
    ok &= require(frame.state == NavigationEngineAgentState::succeeded && !frame.movement.valid
                      && factories == 0,
                  "host teleport arrival is observed without constructing an executor");
    return ok;
}

bool guidedEngineConnection() {
    using namespace beyond_the_stars;
    NavigationEngine engine;
    const auto from =
        engine.registerProvider(std::make_shared<BoxProvider>(Aabb{{0, 0, 0}, {2, 2, 2}}));
    const auto to =
        engine.registerProvider(std::make_shared<BoxProvider>(Aabb{{4, 0, 0}, {6, 2, 2}}));
    if (!from || !to)
        return false;
    NavigationConnection link;
    link.from = from.region;
    link.to = to.region;
    link.entry = {1, 1, 1};
    link.exit = {5, 1, 1};
    link.action = NavAction::fromName("test.guided");
    link.constraint.motion = NavigationTransitionMotion::guided;
    link.constraint.maximumSpeed = 5;
    link.constraint.guidePoints = {link.entry, {3, 1, 1}, link.exit};
    link.bidirectional = true;
    LinkCollision collision;
    bool ok = require(engine.connectGuidedRegions(link, collision, 0.2F).has_value()
                          && collision.sweeps == 4,
                      "Engine must publish a valid rail with exactly one directed sweep pass");
    collision.blocked = true;
    ok &= require(!engine.connectGuidedRegions(link, collision, 0.2F),
                  "Engine must reject collision instead of falling back to authored registration");
    collision.blocked = false;
    auto mismatched = link;
    mismatched.exit.x -= 0.25F;
    ok &= require(!engine.connectGuidedRegions(mismatched, collision, 0.2F),
                  "Engine must reject an endpoint different from the validated rail");
    collision.duringSweep = [&] { static_cast<void>(engine.removeRegion(to.region)); };
    ok &= require(!engine.connectGuidedRegions(link, collision, 0.2F),
                  "Engine must reject a provider removed by the synchronous collision callback");
    return ok;
}

class ObservableProvider final : public beyond_the_stars::INavigationProvider {
public:
    ObservableProvider(beyond_the_stars::Aabb bounds, beyond_the_stars::Vec3 marker, float cost)
        : bounds_(bounds), marker_(marker), cost_(cost) {}

    [[nodiscard]] beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    [[nodiscard]] bool valid() const noexcept override {
        return bounds_.valid();
    }
    [[nodiscard]] beyond_the_stars::Aabb bounds() const noexcept override {
        return bounds_;
    }
    [[nodiscard]] beyond_the_stars::PathResult
    findPath(beyond_the_stars::Vec3 start,
             beyond_the_stars::Vec3 goal,
             const beyond_the_stars::QueryOptions&) const override {
        using namespace beyond_the_stars;
        calls_.fetch_add(1, std::memory_order_relaxed);
        Path path;
        path.points = {{start}, {marker_}, {goal}};
        path.length = distance(start, marker_) + distance(marker_, goal);
        path.cost = cost_;
        return {PathStatus::success, std::move(path), {}};
    }
    [[nodiscard]] std::uint64_t calls() const noexcept {
        return calls_.load(std::memory_order_relaxed);
    }

private:
    beyond_the_stars::Aabb bounds_;
    beyond_the_stars::Vec3 marker_;
    float cost_{};
    mutable std::atomic_uint64_t calls_;
};

class CancellableProvider final : public beyond_the_stars::INavigationProvider {
public:
    [[nodiscard]] beyond_the_stars::NavDomain domain() const noexcept override {
        return beyond_the_stars::navigation_domains::ground;
    }
    [[nodiscard]] bool valid() const noexcept override {
        return true;
    }
    [[nodiscard]] beyond_the_stars::Aabb bounds() const noexcept override {
        return {{-8.0F, -8.0F, -8.0F}, {8.0F, 8.0F, 8.0F}};
    }
    [[nodiscard]] beyond_the_stars::PathResult
    findPath(beyond_the_stars::Vec3,
             beyond_the_stars::Vec3,
             const beyond_the_stars::QueryOptions& options) const override {
        started_.store(true, std::memory_order_release);
        while (!options.execution.cancellationRequested())
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        return {beyond_the_stars::PathStatus::cancelled, {}, "cancelled by Engine"};
    }
    [[nodiscard]] bool started() const noexcept {
        return started_.load(std::memory_order_acquire);
    }

private:
    mutable std::atomic_bool started_;
};

bool driveToGoal(beyond_the_stars::NavigationEngine& engine,
                 beyond_the_stars::NavigationEngineAgentHandle agent,
                 beyond_the_stars::MovementState& state) {
    using namespace beyond_the_stars;
    for (std::size_t iteration = 0; iteration < 32; ++iteration) {
        NavigationEngineFrame frame = engine.update(agent, state, 0.1F);
        const auto readyDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (frame.state == NavigationEngineAgentState::awaitingPath
               && std::chrono::steady_clock::now() < readyDeadline) {
            std::this_thread::yield();
            frame = engine.update(agent, state, 0.1F);
        }
        if (frame.state == NavigationEngineAgentState::succeeded)
            return true;
        if (frame.state == NavigationEngineAgentState::failed
            || frame.state == NavigationEngineAgentState::cancelled) {
            std::cerr << "engine update failed: state=" << static_cast<int>(frame.state)
                      << " path_status=" << static_cast<int>(frame.pathStatus)
                      << " message=" << frame.message << '\n';
            return false;
        }
        if (frame.movement.valid) {
            state.position = frame.movement.target;
            state.velocity = {};
            state.acceleration = {};
        }
    }
    std::cerr << "engine did not reach its goal within the deterministic update budget\n";
    return false;
}

bool engineMetadataAdmission() {
    using namespace beyond_the_stars;
    std::size_t refused{}, accepted{};
    for (std::size_t allowance = 0; allowance <= 4096; allowance += 32) {
        NavigationEngineSettings settings;
        settings.maximumRetainedBytes = allowance;
        bool constructed{};
        try {
            NavigationEngine engine(settings);
            constructed = true;
            const auto added = engine.registerProvider(
                std::make_shared<BoxProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}));
            if (added) {
                ++accepted;
            } else {
                ++refused;
                if (!require(added.status == NavigationEngineStatus::budgetExceeded
                                 && engine.regionCount() == 0,
                             "metadata refusal must return a typed failure without a region"))
                    return false;
            }
            if (!require(engine.runtimeStats().retainedPayloadBytes <= allowance,
                         "Engine metadata must stay within its admitted ceiling"))
                return false;
        } catch (const std::bad_alloc&) {
            if (!require(!constructed, "region registration must translate admission exceptions"))
                return false;
        }
    }
    return require(refused > 0 && accepted > 0,
                   "Engine sweep must cross refused and admitted registrations");
}

bool engineCacheCeiling() {
    using namespace beyond_the_stars;
    NavigationEngine calibration;
    const auto region =
        calibration.registerProvider(std::make_shared<BoxProvider>(Aabb{{0, -2, -2}, {4, 2, 2}}));
    const auto otherRegion =
        calibration.registerProvider(std::make_shared<BoxProvider>(Aabb{{10, -2, -2}, {14, 2, 2}}));
    const auto metadataBytes = calibration.runtimeStats().retainedPayloadBytes;
    const auto probe = calibration.createAgent();
    if (!region || !otherRegion || !probe || !calibration.navigate(*probe, {1, 0, 0}, {3, 0, 0}))
        return require(false, "cache calibration must produce a valid Engine route");
    const auto entryBytes = calibration.cacheStats().retainedBytes;
    const auto planBytes =
        calibration.runtimeStats().retainedPayloadBytes - entryBytes - metadataBytes;
    if (!require(entryBytes > 0, "Engine calibration must actually cache a path"))
        return false;
    NavigationEngineSettings settings;
    settings.maximumCachedPathBytes = entryBytes * 3;
    // The old destination queue and new token coexist with the accepted request until publication.
    // Measure implementation-specific deque/control-block storage rather than hardcode STL sizes.
    settings.maximumRetainedBytes =
        entryBytes * 2 + planBytes + metadataBytes + test::requestStagingBytes();
    NavigationEngine bounded(settings);
    const auto agent = bounded.createAgent();
    if (!agent)
        return false;
    bool ok = true;
    std::vector<NavigationRegionHandle> regions;
    regions.reserve(2);
    for (int index = 0; index < 2; ++index) {
        const float offset = static_cast<float>(index) * 10.0F;
        const auto added = bounded.registerProvider(
            std::make_shared<BoxProvider>(Aabb{{offset, -2, -2}, {offset + 4, 2, 2}}));
        if (added)
            regions.push_back(added.region);
    }
    // Keep registry metadata constant while alternating distinct queries between two providers.
    // The ceiling must evict cached payloads, not starve unrelated provider registrations.
    for (int index = 0; index < 16; ++index) {
        const float offset = static_cast<float>(index % 2) * 10.0F;
        const auto route = bounded.navigate(
            *agent, {offset + 1, 0, 0}, {offset + 2 + static_cast<float>(index) / 32, 0, 0});
        const auto stats = bounded.cacheStats();
        ok &= require(
            regions.size() == 2 && route && stats.retainedBytes > 0
                && stats.retainedBytes <= settings.maximumRetainedBytes && stats.entries <= 2
                && bounded.runtimeStats().retainedPayloadBytes
                       == stats.retainedBytes + planBytes + metadataBytes,
            "Engine-created regions must share one ceiling and still return valid routes");
    }
    ok &= require(bounded.cacheStats().evictions > 0,
                  "Engine pressure must reclaim other regions instead of disabling caching");
    ok &= require(calibration.cacheStats().retainedBytes == entryBytes
                      && calibration.cacheStats().evictions == 0,
                  "separate Engines must not share cache pressure");
    ok &= require(bounded.destroyAgent(*agent), "destroying the agent must release its owned plan");
    for (const auto handle : regions)
        ok &= require(bounded.removeRegion(handle), "cached regions must remain removable");
    ok &= require(bounded.cacheStats().retainedBytes == 0 && bounded.cacheStats().entries == 0,
                  "removing all regions must release the Engine cache payload");
    return ok;
}

bool observationLoop() {
    using namespace beyond_the_stars;
    NavigationEngine engine;
    auto region = engine.registerProvider(
        std::make_shared<ObservableProvider>(Aabb{{-2, -2, -2}, {12, 2, 2}}, Vec3{10, 0, 0}, 20));
    auto agent = engine.agent([](NavigationAgentSetup& a) { a.noLocomotion(); });
    if (!region || !agent || !engine.navigate(*agent, {0, 0, 0}, {0, 0, 0}))
        return false;
    MovementState state;
    bool ok = require(engine.update(*agent, state, .1F).state == NavigationEngineAgentState::moving,
                      "coincident endpoints must not complete an unobserved loop");
    state.position = {10, 0, 0};
    ok &= require(engine.update(*agent, state, .1F).state == NavigationEngineAgentState::moving,
                  "loop midpoint is not its destination");
    state.position = {0, 0, 0};
    ok &= require(engine.update(*agent, state, .1F).state == NavigationEngineAgentState::succeeded,
                  "consumed edges must not prevent arrival after a loop");
    return ok;
}

} // namespace

int main(int argc, char** argv) {
    if (!observationOnly(argc > 1 ? argv[1] : nullptr) || !observationActions()
        || !observationLoop())
        return EXIT_FAILURE;
    using namespace beyond_the_stars;
    bool ok = true;

    ok &= engineMetadataAdmission();
    ok &= engineCacheCeiling();
    ok &= guidedEngineConnection();

    NavigationEngine engine;
    const NavigationRegionResult left = engine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{-4.0F, -2.0F, -2.0F}, {0.0F, 2.0F, 2.0F}}));
    const NavigationRegionResult right = engine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{0.0F, -2.0F, -2.0F}, {4.0F, 2.0F, 2.0F}}));
    const auto agent = engine.createAgent();
    MovementState movement;
    movement.position = {-3.0F, 0.0F, 0.0F};
    ok &= require(engine.valid() && left && right && agent && engine.regionCount() == 2
                      && engine.agentCount() == 1,
                  "engine facade must own valid regions and agents");
    if (agent) {
        const NavigationStartResult started =
            engine.navigate(*agent, movement.position, {3.0F, 0.0F, 0.0F});
        ok &= require(started && driveToGoal(engine, *agent, movement),
                      "engine facade must plan and follow across touching regions");
        const auto route = engine.route(*agent);
        ok &= require(route && route->segmentCount == 2 && route->transitionCount == 1,
                      "engine route view must preserve multi-region topology for tooling");
        const NavigationStartResult rejected =
            engine.navigate(*agent, movement.position, {100.0F, 0.0F, 0.0F});
        ok &= require(!rejected && rejected.status == NavigationEngineStatus::noRoute
                          && rejected.pathStatus == PathStatus::noPath && !rejected.message.empty(),
                      "engine navigation must expose the provider failure instead of accepting an "
                      "empty route");

        const NavigationEngineAgentHandle staleAgent = *agent;
        ok &= require(engine.destroyAgent(staleAgent) && !engine.destroyAgent(staleAgent)
                          && engine.status(staleAgent).state == NavigationEngineAgentState::unknown,
                      "engine agent handles must reject stale slots");
    }

    NavigationEngine lifecycleEngine;
    const auto observable = std::make_shared<ObservableProvider>(
        Aabb{{-8.0F, -8.0F, -8.0F}, {8.0F, 8.0F, 8.0F}}, Vec3{0.0F, 0.5F, 0.0F}, 4.0F);
    const NavigationRegionResult observableRegion = lifecycleEngine.registerProvider(observable);
    const auto lifecycleAgent = lifecycleEngine.createAgent();
    if (observableRegion && lifecycleAgent) {
        const Vec3 start{-2.0F, 0.0F, 0.0F};
        const Vec3 goal{2.0F, 0.0F, 0.0F};
        NavigationEngineRequest async = lifecycleEngine.navigateAsync(*lifecycleAgent, start, goal);
        ok &= require(async.valid() && async.waitFor(std::chrono::seconds(2)) && async.result()
                          && static_cast<bool>(*async.result()),
                      "Engine asynchronous requests must complete natively");
        const std::uint64_t afterColdQuery = observable->calls();
        ok &= require(lifecycleEngine.navigate(*lifecycleAgent, start, goal)
                          && observable->calls() == afterColdQuery
                          && lifecycleEngine.cacheStats().hits > 0,
                      "Engine-managed providers must reuse exact compatible paths");
        lifecycleEngine.notifyNavigationChanged({{-0.25F, -0.25F, -0.25F}, {0.25F, 0.25F, 0.25F}});
        MovementState changedState;
        changedState.position = start;
        static_cast<void>(lifecycleEngine.update(*lifecycleAgent, changedState, 0.1F));
        const auto replanDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (lifecycleEngine.status(*lifecycleAgent).state
                   == NavigationEngineAgentState::awaitingPath
               && std::chrono::steady_clock::now() < replanDeadline)
            std::this_thread::yield();
        ok &= require(
            observable->calls() > afterColdQuery
                && lifecycleEngine.runtimeStats().automaticRepaths > 0,
            "A local world change must invalidate and automatically replan an active route");

        NavigationTemporaryObstacleObservation obstacle;
        obstacle.id = 7;
        obstacle.bounds = {{-0.5F, -0.5F, -0.5F}, {0.5F, 0.5F, 0.5F}};
        obstacle.deltaSeconds = 1.0F;
        ok &= require(lifecycleEngine.observeTemporaryObstacle(obstacle)
                          == NavigationTemporaryObstacleState::integrated,
                      "Stationary obstacles must be promoted by the Engine policy");
        obstacle.speed = 1.0F;
        ok &= require(lifecycleEngine.observeTemporaryObstacle(obstacle)
                          == NavigationTemporaryObstacleState::observing,
                      "A promoted obstacle must leave navigation as soon as it moves");
    }

    NavigationEngine waypointEngine;
    const auto waypointRegion = waypointEngine.registerProvider(
        std::make_shared<BoxProvider>(Aabb{{-8.0F, -8.0F, -8.0F}, {8.0F, 8.0F, 8.0F}}));
    const auto waypointAgent = waypointEngine.createAgent();
    const std::vector<Vec3> destinations{
        {-1.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, {3.0F, 0.0F, 0.0F}};
    MovementState waypointMovement;
    waypointMovement.position = {-2.0F, 0.0F, 0.0F};
    if (waypointRegion && waypointAgent) {
        ok &= require(static_cast<bool>(waypointEngine.navigateThrough(
                          *waypointAgent, waypointMovement.position, destinations)),
                      "Engine multi-waypoint routes must be accepted by the public facade");
        ok &= require(driveToGoal(waypointEngine, *waypointAgent, waypointMovement)
                          && distance(waypointMovement.position, destinations.back()) < 0.01F,
                      "Engine multi-waypoint routes must advance lazily through every destination");
    }

    NavigationEngine cancellationEngine;
    const auto cancellable = std::make_shared<CancellableProvider>();
    const auto cancellationRegion = cancellationEngine.registerProvider(cancellable);
    const auto cancellationAgent = cancellationEngine.createAgent();
    if (cancellationRegion && cancellationAgent) {
        NavigationEngineRequest request = cancellationEngine.navigateAsync(
            *cancellationAgent, {-1.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F});
        const auto startDeadline = std::chrono::steady_clock::now() + std::chrono::seconds{2};
        while (!cancellable->started() && std::chrono::steady_clock::now() < startDeadline)
            std::this_thread::yield();
        ok &= require(cancellable->started() && cancellationEngine.cancel(*cancellationAgent)
                          && request.waitFor(std::chrono::seconds{2})
                          && request.state() == NavigationEngineRequestState::cancelled,
                      "Engine cancellation must stay cooperative while a worker owns planning");
    }

    NavigationEngine lodEngine;
    const auto fine = std::make_shared<ObservableProvider>(
        Aabb{{-8.0F, -8.0F, -8.0F}, {8.0F, 8.0F, 8.0F}}, Vec3{0.0F, 1.0F, 0.0F}, 10.0F);
    const auto coarse = std::make_shared<ObservableProvider>(
        Aabb{{-8.0F, -8.0F, -8.0F}, {8.0F, 8.0F, 8.0F}}, Vec3{0.0F, 2.0F, 0.0F}, 10.0F);
    NavigationRegionPolicy finePolicy;
    finePolicy.maximumAgentRadius = 0.5F;
    finePolicy.traversalCostScale = 0.5F;
    finePolicy.detailLevel = 2;
    NavigationRegionPolicy coarsePolicy;
    coarsePolicy.minimumAgentRadius = 0.5F;
    coarsePolicy.traversalCostScale = 2.0F;
    coarsePolicy.detailLevel = 1;
    const auto fineRegion = lodEngine.registerProvider(fine, finePolicy);
    const auto coarseRegion = lodEngine.registerProvider(coarse, coarsePolicy);
    NavigationAgentSettings smallAgentSettings;
    smallAgentSettings.body.radius = 0.25F;
    const auto smallAgent = lodEngine.createAgent(smallAgentSettings);
    if (fineRegion && coarseRegion && smallAgent) {
        ok &= require(static_cast<bool>(
                          lodEngine.navigate(*smallAgent, {-2.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F})),
                      "Overlapping navigation LODs must produce a route");
        const auto selected = lodEngine.route(*smallAgent);
        ok &= require(selected && selected->path.points.size() >= 3
                          && selected->path.points[1].position.y == 1.0F,
                      "Agent radius and cost policy must select the compatible best LOD");
    }

    const NavigationRegionHandle staleRegion = left.region;
    NavigationEngineSettings noPlanSettings;
    noPlanSettings.maximumCachedPaths = 0;
    VolumeBuildSettings noPlanVolumeSettings;
    noPlanVolumeSettings.voxelSize = 1.0F;
    noPlanVolumeSettings.maximumVoxelCount = 64;
    NavigationAgentSettings noPlanAgentSettings;
    noPlanAgentSettings.domains = {navigation_domains::volume};
    // Include construction peaks and transaction scratch, not just steady bytes after publication.
    const auto canPrepare = [&](std::size_t bytes) {
        auto probeSettings = noPlanSettings;
        probeSettings.maximumRetainedBytes = bytes;
        try {
            NavigationEngine probe(probeSettings);
            if (!probe.buildVolume(TriangleSoup{}, {{0, 0, 0}, {4, 4, 4}}, noPlanVolumeSettings))
                return false;
            const auto preparedAgent = probe.createAgent(noPlanAgentSettings);
            return preparedAgent && probe.appendDestination(*preparedAgent, {2.5F, 2.5F, 2.5F});
        } catch (const std::bad_alloc&) {
            return false;
        }
    };
    std::size_t lower{}, upper = 1'048'576;
    ok &= require(canPrepare(upper), "no-plan fixture must be constructible before calibration");
    while (lower < upper) {
        const auto middle = lower + (upper - lower) / 2;
        if (canPrepare(middle))
            upper = middle;
        else
            lower = middle + 1;
    }
    noPlanSettings.maximumRetainedBytes = upper + test::requestStagingBytes();
    NavigationEngine noPlanEngine(noPlanSettings);
    const auto noPlanRegion =
        noPlanEngine.buildVolume(TriangleSoup{}, {{0, 0, 0}, {4, 4, 4}}, noPlanVolumeSettings);
    const auto noPlanAgent = noPlanEngine.createAgent(noPlanAgentSettings);
    if (noPlanAgent)
        ok &= noPlanEngine.appendDestination(*noPlanAgent, {2.5F, 2.5F, 2.5F});
    const auto noPlanMetadata = noPlanEngine.runtimeStats().retainedPayloadBytes;
    ok &= require(noPlanRegion && noPlanAgent, "budget fixture must have a navigable Volume");
    if (noPlanAgent) {
        const auto rejected =
            noPlanEngine.navigate(*noPlanAgent, {1.5F, 1.5F, 1.5F}, {2.5F, 2.5F, 2.5F});
        ok &= require(rejected.status == NavigationEngineStatus::budgetExceeded
                          && rejected.pathStatus == PathStatus::budgetExceeded
                          && !noPlanEngine.motionPlan(*noPlanAgent)
                          && noPlanEngine.runtimeStats().retainedPayloadBytes == noPlanMetadata,
                      "Engine must reject unadmitted motion without exposing a partial plan");
    }
    ok &= require(engine.removeRegion(staleRegion) && !engine.removeRegion(staleRegion),
                  "engine region handles must reject stale slots");

    TriangleSoup emptyGeometry;
    NavigationEngine volumeEngine;
    VolumeBuildSettings volumeSettings;
    volumeSettings.voxelSize = 1.0F;
    volumeSettings.maximumVoxelCount = 64;
    const NavigationRegionResult volume = volumeEngine.buildVolume(
        emptyGeometry, {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, volumeSettings);
    NavigationAgentSettings volumeAgentSettings;
    volumeAgentSettings.domains = {navigation_domains::volume};
    const auto volumeAgent = volumeEngine.createAgent(volumeAgentSettings);
    ok &= require(volume && volume.domain == navigation_domains::volume && volumeAgent,
                  "engine must build and register an SVO volume without manual provider wiring");
    if (volumeAgent) {
        MovementState volumeMovement;
        volumeMovement.position = {1.5F, 1.5F, 1.5F};
        const NavigationStartResult started =
            volumeEngine.navigate(*volumeAgent, volumeMovement.position, {2.5F, 2.5F, 2.5F});
        const auto motion = volumeEngine.motionPlan(*volumeAgent);
        ok &= require(motion && motion->status() == MotionPlanStatus::certifiedProvider
                          && motion->trajectory() && motion->constraintStamp()
                          && motion->constraintStamp()->domain == navigation_domains::volume,
                      "Engine must automatically retain and certify Volume motion, through managed "
                      "providers");
        if (!started)
            std::cerr << "SVO navigation start failed: status=" << static_cast<int>(started.status)
                      << " path_status=" << static_cast<int>(started.pathStatus)
                      << " message=" << started.message << '\n';
        ok &= require(started && driveToGoal(volumeEngine, *volumeAgent, volumeMovement),
                      "engine-built SVO volume must use the standard planning and runtime path");
    }

#if defined(BEYONDTHESTARS_HAS_GROUND)
    TriangleSoup floor({
        {{-4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}, {-4.0F, 4.0F, 0.0F}},
        {{-4.0F, -4.0F, 0.0F}, {4.0F, -4.0F, 0.0F}, {4.0F, 4.0F, 0.0F}},
    });
    NavigationEngine groundEngine;
    const NavigationRegionResult ground =
        groundEngine.buildGround(floor, {{-4.0F, -4.0F, -1.0F}, {4.0F, 4.0F, 2.0F}});
    const auto debug = groundEngine.captureGroundDebug(ground.region);
    ok &= require(ground && debug && !debug->polygons.empty()
                      && NavigationGroundSettings{}.buildSettings().maximumGeneratedLinks > 0,
                  "ground preset must build renderable data with traversal links enabled");
    const auto walkingAgent = groundEngine.createAgent();
    ok &= require(walkingAgent.has_value(), "Ground motion agent must be created");
    if (walkingAgent) {
        const auto started = groundEngine.navigate(*walkingAgent, {-3, -3, 0}, {3, 3, 0});
        const auto plan = groundEngine.motionPlan(*walkingAgent);
        ok &= require(
            started && plan && plan->status() == MotionPlanStatus::certifiedGround,
            "Engine must publish the certified Ground plan actually used by the controller");
        if (plan && plan->trajectory()) {
            MovementState observed;
            observed.position = plan->path().points.front().position;
            const auto frame = groundEngine.update(*walkingAgent, observed, 0.05F);
            ok &= require(frame.movement.valid
                              && plan->constraint()->permitsSegment(
                                  observed.position, frame.movement.target, 0.0F),
                          "Engine look-ahead steering must stay inside the certified corridor");
            static_cast<void>(groundEngine.cancel(*walkingAgent));
            ok &= require(plan->trajectory()->sample(0).has_value(),
                          "captured plans must survive cancellation and controller destruction");
        }
    }
#endif

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
