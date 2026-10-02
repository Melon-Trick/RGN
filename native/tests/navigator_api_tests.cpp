
#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/configuration/navigation_move_setup.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/engine/query_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <thread>
using namespace rgn;
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
using Navigator = std::unique_ptr<RgnNavigator, decltype(&rgn_navigation_navigator_destroy)>;
using Events =
    std::unique_ptr<RgnNavigatorEvents, decltype(&rgn_navigation_navigator_events_destroy)>;
Navigator create(const RgnNavigationWorld& world,
                 const RgnNavigationScheduler& scheduler,
                 const RgnNavigationModifiers* modifiers) {
    RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementControllerSettings controller = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnNavigator* value{};
    check(rgn_navigation_navigator_create(
              &world, &scheduler, modifiers, &profile, &controller, &value)
                  == 0
              && value,
          "navigator creation");
    return {value, rgn_navigation_navigator_destroy};
}
RgnNavigatorOutput update(RgnNavigator* value, const RgnMovementState& state) {
    RgnNavigatorOutput out = RGN_NAVIGATOR_OUTPUT_INIT;
    check(rgn_navigation_navigator_update(value, &state, .01F, &out) == 0, "update");
    return out;
}
void wait(RgnNavigator* value, const RgnMovementState& state) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    RgnNavigatorInfo info = RGN_NAVIGATOR_INFO_INIT;
    do {
        static_cast<void>(update(value, state));
        check(rgn_navigation_navigator_info(value, &info) == 0, "info");
        std::this_thread::yield();
    } while (info.state == RGN_MOVE_AWAITING_PATH && std::chrono::steady_clock::now() < deadline);
    check(info.state == RGN_MOVE_MOVING || info.state == RGN_MOVE_HOLDING
              || info.state == RGN_MOVE_SUCCEEDED,
          "async activation");
}
void wait(NavigationNavigator& value, const MovementState& state) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    do {
        static_cast<void>(value.update(state, .01F));
        std::this_thread::yield();
    } while (value.state() == NavigationMoveState::awaitingPath
             && std::chrono::steady_clock::now() < deadline);
    check(value.state() == NavigationMoveState::moving
              || value.state() == NavigationMoveState::holding
              || value.state() == NavigationMoveState::succeeded,
          "native activation");
}
void run() {
    const auto built = Volume::empty({{0, 0, 0}, {16, 8, 8}}, {1, 0, 65536});
    check(static_cast<bool>(built), "world");
    auto world = std::make_unique<RgnNavigationWorld>();
    check(world->value->registerVolume(built.volume), "world registration");
    auto workers = std::make_unique<RgnNavigationScheduler>();
    workers->value =
        std::make_shared<NavigationQueryScheduler>(NavigationQuerySchedulerSettings{1, 16});
    RgnNavigationModifiers* rawModifiers{};
    check(rgn_navigation_modifiers_create(32, &rawModifiers) == 0, "modifiers");
    std::unique_ptr<RgnNavigationModifiers, decltype(&rgn_navigation_modifiers_destroy)> modifiers(
        rawModifiers, rgn_navigation_modifiers_destroy);
    auto actual = create(*world, *workers, modifiers.get());
    world.reset();
    workers.reset();
    modifiers.reset(); // No borrowed service pointers may remain.
    VolumeRegistry registry;
    check(registry.registerVolume(built.volume), "native registry");
    NavigationQueryScheduler scheduler({1, 16});
    NavigationModifierSystem nativeModifiers;
    NavigationNavigator expected(registry, scheduler, {}, {}, &nativeModifiers);
    const auto policy = navigationMoveSettings([](auto& s) {
        s.maximumQueryRuntime(std::chrono::milliseconds(2000))
            .replanCheckInterval(.01F)
            .arrivalDistance(.25F)
            .maximumReplans(8)
            .queryPriority(-2)
            .maximumInterVolumeGap(0)
            .trackedTargetRepathDistance(.5F)
            .query(QueryOptions{})
            .usage(NavigationUsagePolicy{});
    });
    RgnNavigationMoveSettings input = RGN_NAVIGATION_MOVE_SETTINGS_INIT;
    input.maximum_query_runtime_ms = 2000;
    input.replan_check_interval = .01F;
    input.maximum_replans = 8;
    input.query_priority = -2;
    input.tracked_target_repath_distance = .5F;
    const Vec3 start{1.5F, 3.5F, 3.5F};
    const RgnVec3 position{start.x, start.y, start.z};
    const std::array<Vec3, 2> goals{{{8.5F, 3.5F, 3.5F}, {12.5F, 3.5F, 3.5F}}};
    const std::array<RgnVec3, 2> targets{{{8.5F, 3.5F, 3.5F}, {12.5F, 3.5F, 3.5F}}};
    uint64_t request{};
    check(rgn_navigation_navigator_request(actual.get(),
                                           RGN_NAVIGATOR_MOVE_THROUGH,
                                           &position,
                                           targets.data(),
                                           2,
                                           &input,
                                           &request)
              == 0,
          "request");
    const auto id = expected.moveThrough(start, goals, policy);
    check(id && *id == request, "request identities");
    uint64_t refused = 123;
    check(rgn_navigation_navigator_request(
              actual.get(), 99, &position, targets.data(), 2, &input, &refused)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && refused == 0,
          "unknown request kind");
    RgnMovementState observed = RGN_MOVEMENT_STATE_INIT;
    observed.position = position;
    MovementState state;
    state.position = start;
    wait(actual.get(), observed);
    wait(expected, state);
    const RgnVec3 extra{14.5F, 3.5F, 3.5F}, look{1.5F, 7.5F, 3.5F};
    uint32_t accepted{};
    check(rgn_navigation_navigator_append_destination(actual.get(), &extra, &accepted) == 0
              && accepted && expected.appendDestination({extra.x, extra.y, extra.z}),
          "append");
    check(rgn_navigation_navigator_look_target(actual.get(), &look, &accepted) == 0 && accepted
              && expected.setLookTarget(Vec3{look.x, look.y, look.z}),
          "look");
    const auto frame = update(actual.get(), observed);
    const auto native = expected.update(state, .01F);
    check(frame.state == static_cast<uint32_t>(native.state) && frame.request == native.request
              && frame.destinations_remaining == native.destinationsRemaining
              && frame.replan_count == native.replanCount && frame.movement.valid == 1
              && frame.movement.desired_forward.y == native.movement.desiredForward.y
              && frame.movement.desired_speed == native.movement.desiredSpeed
              && frame.movement.remaining_distance == native.movement.remainingDistance,
          "native frame parity");
    RgnNavigatorEvents* raw{};
    check(rgn_navigation_navigator_drain_events(actual.get(), &raw) == 0, "drain");
    Events events(raw, rgn_navigation_navigator_events_destroy);
    const auto expectedEvents = expected.drainEvents();
    uint64_t count{};
    check(rgn_navigation_navigator_events_count(raw, &count) == 0 && count == expectedEvents.size(),
          "event count");
    for (uint64_t i = 0; i < count; ++i) {
        RgnNavigationMoveEvent event{};
        check(rgn_navigation_navigator_event(raw, i, &event) == 0
                  && event.type
                         == static_cast<uint32_t>(expectedEvents[static_cast<std::size_t>(i)].type)
                  && event.request == request
                  && event.path_status
                         == static_cast<uint32_t>(
                             expectedEvents[static_cast<std::size_t>(i)].pathStatus),
              "ordered lifecycle parity");
    }
    check(rgn_navigation_navigator_look_target(actual.get(), nullptr, &accepted) == 0 && accepted,
          "clear look");
    check(rgn_navigation_navigator_cancel(actual.get(), &accepted) == 0 && accepted
              && expected.cancel(),
          "cancel");
    check(rgn_navigation_navigator_cancel(actual.get(), &accepted) == 0 && !accepted
              && !expected.cancel(),
          "cancel twice");
    check(rgn_navigation_navigator_reset(actual.get()) == 0, "reset");
    expected.reset();
    check(rgn_navigation_navigator_request(
              actual.get(), RGN_NAVIGATOR_TRACK, &position, &position, 1, &input, &request)
              == 0,
          "track at start");
    wait(actual.get(), observed);
    check(update(actual.get(), observed).state == RGN_MOVE_HOLDING, "holding");
    check(rgn_navigation_navigator_update_target(actual.get(), &extra, &accepted) == 0 && accepted,
          "move tracked goal");
    check(update(actual.get(), observed).state == RGN_MOVE_AWAITING_PATH, "resume tracking");
    wait(actual.get(), observed);
    check(rgn_navigation_navigator_stop(actual.get(), &accepted) == 0 && accepted, "stop");
    check(update(actual.get(), observed).state == RGN_MOVE_SUCCEEDED, "completed stop");
    actual.reset();
    check(rgn_navigation_navigator_events_count(raw, &count) == 0 && count == expectedEvents.size(),
          "events survive navigator");
    RgnNavigationMoveEvent untouched{};
    untouched.request = 123;
    check(rgn_navigation_navigator_event(raw, count, &untouched) == RGN_NAVIGATION_INVALID_ARGUMENT
              && untouched.request == 123,
          "invalid event read is transactional");
}
} // namespace
int main() {
    try {
        run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
