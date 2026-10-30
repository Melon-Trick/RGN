#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <thread>
#include <utility>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool waitUntilActive(rgn::NavigationNavigator& navigator, const rgn::MovementState& movement) {
    using namespace rgn;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (navigator.state() == NavigationMoveState::awaitingPath
           && std::chrono::steady_clock::now() < deadline) {
        static_cast<void>(navigator.update(movement, 0.01F));
        std::this_thread::yield();
    }
    return navigator.state() == NavigationMoveState::moving
           || navigator.state() == NavigationMoveState::holding
           || navigator.state() == NavigationMoveState::succeeded;
}

bool containsEvent(const std::vector<rgn::NavigationMoveEvent>& events,
                   rgn::NavigationMoveEventType type) {
    return std::any_of(
        events.begin(), events.end(), [type](const auto& event) { return event.type == type; });
}

bool settingsAreRetained(rgn::VolumeRegistry& registry, rgn::NavigationQueryScheduler& scheduler) {
    using namespace rgn;
    MovementControllerSettings settings;
    auto strategy = std::make_shared<SmoothingStrategy>(
        [](const SmoothingContext&, std::span<Vec3>) { return false; });
    std::weak_ptr<const SmoothingStrategy> lifetime = strategy;
    const auto* identity = strategy.get();
    settings.motionPlan.smoothing.strategy = strategy;
    bool ok = true;
    {
        NavigationNavigator original(registry, scheduler, {}, settings);
        settings.motionPlan.smoothing.strategy.reset();
        strategy.reset();
        settings.waypointTolerance = std::numeric_limits<float>::quiet_NaN();
        auto retained = lifetime.lock();
        ok &= require(original.valid() && retained && retained.get() == identity,
                      "navigator must own its settings and retain the selected strategy");
        retained.reset();
        NavigationNavigator moved(std::move(original));
        ok &= require(moved.valid() && !lifetime.expired(),
                      "navigator move must preserve the retained strategy");
    }
    return require(lifetime.expired(), "navigator destruction must release its strategy") && ok;
}

} // namespace

int main() {
    using namespace rgn;
    bool ok = true;

    NavigationMoveSettings invalidSettings;
    invalidSettings.arrivalDistance = std::numeric_limits<float>::quiet_NaN();
    ok &= require(!invalidSettings.valid(), "non-finite navigator settings must be rejected");

    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {16.0F, 8.0F, 8.0F}}, {1.0F, 0.0F, 65'536});
    if (!built)
        return EXIT_FAILURE;
    VolumeRegistry registry;
    if (!registry.registerVolume(built.volume))
        return EXIT_FAILURE;
    NavigationQueryScheduler scheduler({1, 16});
    ok &= settingsAreRetained(registry, scheduler);
    NavigationNavigator navigator(registry, scheduler);
    MovementState movement;
    movement.position = {1.5F, 3.5F, 3.5F};

    ok &= require(navigator.valid(), "a navigator with valid services must be usable");
    ok &= require(!navigator.moveThrough(movement.position, {}).has_value()
                      && navigator.state() == NavigationMoveState::idle,
                  "empty itineraries must not mutate navigator state");

    NavigationMoveSettings settings;
    settings.maximumQueryRuntime = std::chrono::seconds{2};
    settings.replanCheckInterval = 0.01F;
    const std::array<Vec3, 2> destinations{{{8.5F, 3.5F, 3.5F}, {12.5F, 3.5F, 3.5F}}};
    const auto request = navigator.moveThrough(movement.position, destinations, settings);
    ok &= require(request && navigator.requestId() == *request
                      && navigator.state() == NavigationMoveState::awaitingPath,
                  "accepted itineraries must enter the awaiting-path state");
    const auto requestedEvents = navigator.drainEvents();
    ok &= require(containsEvent(requestedEvents, NavigationMoveEventType::requested),
                  "accepted itineraries must emit a requested event");
    ok &= require(waitUntilActive(navigator, movement)
                      && navigator.state() == NavigationMoveState::moving,
                  "completed asynchronous paths must activate movement");
    ok &= require(containsEvent(navigator.drainEvents(), NavigationMoveEventType::pathReady),
                  "path completion must emit a path-ready event");

    ok &= require(navigator.appendDestination({14.5F, 3.5F, 3.5F})
                      && navigator.setLookTarget(Vec3{1.5F, 7.5F, 3.5F}),
                  "active itineraries must accept waypoints and look targets");
    const auto output = navigator.update(movement, 0.01F);
    ok &= require(output.destinationsRemaining == 3 && output.movement.valid
                      && output.movement.desiredForward.y > 0.99F,
                  "navigator output must expose queue depth and look steering");

    ok &= require(navigator.cancel() && !navigator.cancel()
                      && navigator.state() == NavigationMoveState::cancelled,
                  "cancellation must be explicit and idempotent");
    ok &= require(containsEvent(navigator.drainEvents(), NavigationMoveEventType::cancelled),
                  "cancellation must emit a lifecycle event");
    navigator.reset();
    ok &= require(navigator.state() == NavigationMoveState::idle && navigator.requestId() == 0
                      && navigator.drainEvents().empty(),
                  "reset must clear request identity and pending events");

    const auto tracked = navigator.track(movement.position, movement.position, settings);
    ok &= require(tracked && waitUntilActive(navigator, movement)
                      && navigator.state() == NavigationMoveState::holding,
                  "tracking an already reached target must enter holding");
    ok &= require(navigator.updateTrackedTarget({10.5F, 3.5F, 3.5F}),
                  "tracked targets must accept finite updates");
    static_cast<void>(navigator.update(movement, 0.02F));
    ok &=
        require(navigator.state() == NavigationMoveState::awaitingPath
                    && containsEvent(navigator.drainEvents(), NavigationMoveEventType::replanning),
                "moving a tracked target must resume through a replan");
    ok &= require(navigator.stop() && navigator.state() == NavigationMoveState::succeeded,
                  "stop must terminate an active request cleanly");

    NavigationNavigator moved(std::move(navigator));
    ok &= require(
        moved.valid()
            && !navigator.valid(), // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
        "navigator ownership must transfer safely");
    scheduler.shutdown();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
