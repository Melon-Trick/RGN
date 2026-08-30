#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <thread>

namespace {

bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

bool waitUntilActive(
    beyond_the_stars::NavigationNavigator& navigator,
    const beyond_the_stars::MovementState& movement) {
    using namespace beyond_the_stars;
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::seconds(2);
    while (navigator.state() == NavigationMoveState::awaitingPath &&
           std::chrono::steady_clock::now() < deadline) {
        static_cast<void>(navigator.update(movement, 0.01F));
        std::this_thread::yield();
    }
    return navigator.state() == NavigationMoveState::moving ||
           navigator.state() == NavigationMoveState::holding ||
           navigator.state() == NavigationMoveState::succeeded;
}

bool containsEvent(
    const std::vector<beyond_the_stars::NavigationMoveEvent>& events,
    beyond_the_stars::NavigationMoveEventType type) {
    return std::any_of(events.begin(), events.end(),
                       [type](const auto& event) {
                           return event.type == type;
                       });
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    using namespace std::chrono_literals;
    bool ok = true;

    NavigationMoveSettings invalidSettings;
    invalidSettings.arrivalDistance =
        std::numeric_limits<float>::quiet_NaN();
    ok &= require(!invalidSettings.valid(),
                  "non-finite navigator settings must be rejected");

    const auto built = Volume::empty(
        {{0.0F, 0.0F, 0.0F}, {16.0F, 8.0F, 8.0F}},
        {1.0F, 0.0F, 65'536});
    if (!built) return EXIT_FAILURE;
    VolumeRegistry registry;
    if (!registry.registerVolume(built.volume)) return EXIT_FAILURE;
    NavigationQueryScheduler scheduler({1, 16});
    NavigationNavigator navigator(registry, scheduler);
    MovementState movement;
    movement.position = {1.5F, 3.5F, 3.5F};

    ok &= require(navigator.valid(),
                  "a navigator with valid services must be usable");
    ok &= require(!navigator.moveThrough(movement.position, {}).has_value() &&
                      navigator.state() == NavigationMoveState::idle,
                  "empty itineraries must not mutate navigator state");

    NavigationMoveSettings settings;
    settings.maximumQueryRuntime = 2s;
    settings.replanCheckInterval = 0.01F;
    const std::array<Vec3, 2> destinations{{
        {8.5F, 3.5F, 3.5F}, {12.5F, 3.5F, 3.5F}}};
    const auto request = navigator.moveThrough(
        movement.position, destinations, settings);
    ok &= require(request && navigator.requestId() == *request &&
                      navigator.state() == NavigationMoveState::awaitingPath,
                  "accepted itineraries must enter the awaiting-path state");
    const auto requestedEvents = navigator.drainEvents();
    ok &= require(containsEvent(requestedEvents,
                                NavigationMoveEventType::requested),
                  "accepted itineraries must emit a requested event");
    ok &= require(waitUntilActive(navigator, movement) &&
                      navigator.state() == NavigationMoveState::moving,
                  "completed asynchronous paths must activate movement");
    ok &= require(containsEvent(navigator.drainEvents(),
                                NavigationMoveEventType::pathReady),
                  "path completion must emit a path-ready event");

    ok &= require(navigator.appendDestination({14.5F, 3.5F, 3.5F}) &&
                      navigator.setLookTarget(
                          Vec3{1.5F, 7.5F, 3.5F}),
                  "active itineraries must accept waypoints and look targets");
    const auto output = navigator.update(movement, 0.01F);
    ok &= require(output.destinationsRemaining == 3 &&
                      output.movement.valid &&
                      output.movement.desiredForward.y > 0.99F,
                  "navigator output must expose queue depth and look steering");

    ok &= require(navigator.cancel() && !navigator.cancel() &&
                      navigator.state() == NavigationMoveState::cancelled,
                  "cancellation must be explicit and idempotent");
    ok &= require(containsEvent(navigator.drainEvents(),
                                NavigationMoveEventType::cancelled),
                  "cancellation must emit a lifecycle event");
    navigator.reset();
    ok &= require(navigator.state() == NavigationMoveState::idle &&
                      navigator.requestId() == 0 &&
                      navigator.drainEvents().empty(),
                  "reset must clear request identity and pending events");

    const auto tracked = navigator.track(
        movement.position, movement.position, settings);
    ok &= require(tracked && waitUntilActive(navigator, movement) &&
                      navigator.state() == NavigationMoveState::holding,
                  "tracking an already reached target must enter holding");
    ok &= require(navigator.updateTrackedTarget({10.5F, 3.5F, 3.5F}),
                  "tracked targets must accept finite updates");
    static_cast<void>(navigator.update(movement, 0.02F));
    ok &= require(navigator.state() == NavigationMoveState::awaitingPath &&
                      containsEvent(navigator.drainEvents(),
                                    NavigationMoveEventType::replanning),
                  "moving a tracked target must resume through a replan");
    ok &= require(navigator.stop() &&
                      navigator.state() == NavigationMoveState::succeeded,
                  "stop must terminate an active request cleanly");

    NavigationNavigator moved(std::move(navigator));
    ok &= require(moved.valid() &&
                      !navigator.valid(), // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
                  "navigator ownership must transfer safely");
    scheduler.shutdown();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
