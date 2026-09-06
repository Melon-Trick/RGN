#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace {
using namespace beyond_the_stars;

bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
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
                                && observed.state == NavigationEngineAgentState::awaitingPath;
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
} // namespace

int main() {
    bool ok = independentUpdatesAndSupersession(false);
    ok &= independentUpdatesAndSupersession(true);
    ok &= automaticRecovery();
    ok &= boundedQueueRecovery();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
