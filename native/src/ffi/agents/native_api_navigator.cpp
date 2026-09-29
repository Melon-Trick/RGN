#include <beyond_the_stars/engine/agents/navigation_navigator.h>
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/engine/query_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsNavigator {
    std::shared_ptr<VolumeRegistry> world;
    std::shared_ptr<NavigationQueryScheduler> scheduler;
    std::shared_ptr<NavigationModifierSystem> modifiers;
    NavigationNavigator value;
    BtsNavigator(std::shared_ptr<VolumeRegistry> registry,
                 std::shared_ptr<NavigationQueryScheduler> workers,
                 std::shared_ptr<NavigationModifierSystem> changes,
                 NavigationAgentProfile agent,
                 MovementControllerSettings controller)
        : world(std::move(registry)), scheduler(std::move(workers)), modifiers(std::move(changes)),
          value(*world, *scheduler, std::move(agent), std::move(controller), modifiers.get()) {}
};
struct BtsNavigatorEvents {
    std::vector<NavigationMoveEvent> value;
};
namespace {
std::optional<NavigationMoveSettings> settings(const BtsNavigationMoveSettings* input) {
    if (!validStructure(input, sizeof(*input)) || input->reserved
        || input->maximum_replans > std::numeric_limits<std::size_t>::max()
        || input->maximum_query_runtime_ms
               > static_cast<uint64_t>(std::numeric_limits<std::chrono::milliseconds::rep>::max()))
        return std::nullopt;
    NavigationMoveSettings value;
    if (input->query) {
        auto query = convertQuery(input->query);
        if (!query)
            return std::nullopt;
        value.query = std::move(*query);
    }
    if (input->usage) {
        if (!validStructure(input->usage, sizeof(*input->usage)))
            return std::nullopt;
        value.usage = {input->usage->allowed, input->usage->required, input->usage->blocked};
    }
    value.maximumInterVolumeGap = input->maximum_inter_volume_gap;
    value.arrivalDistance = input->arrival_distance;
    value.trackedTargetRepathDistance = input->tracked_target_repath_distance;
    value.replanCheckInterval = input->replan_check_interval;
    value.queryPriority = input->query_priority;
    value.maximumReplans = static_cast<std::size_t>(input->maximum_replans);
    value.maximumQueryRuntime = std::chrono::milliseconds(input->maximum_query_runtime_ms);
    return value.valid() ? std::optional{std::move(value)} : std::nullopt;
}
template <class Operation>
BtsNavigationStatus mutate(BtsNavigator* navigator, uint32_t* accepted, Operation&& operation) {
    if (!navigator || !accepted)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigator operation");
    return protect([&] {
        *accepted = operation(navigator->value) ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    });
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_create(const BtsNavigationWorld* world,
                                const BtsNavigationScheduler* scheduler,
                                const BtsNavigationModifiers* modifiers,
                                const BtsNavigationAgentProfile* agent,
                                const BtsMovementControllerSettings* controller,
                                BtsNavigator** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null navigator output");
    *output = nullptr;
    if (!world || !world->value || !scheduler || !scheduler->value
        || (modifiers && !modifiers->value))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigator services");
    return protect([&]() -> BtsNavigationStatus {
        auto profile = convertAgentProfile(agent);
        auto policy = convertMovementSettings(controller);
        if (!profile || !policy)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigator agent/controller");
        auto value = std::make_unique<BtsNavigator>(world->value,
                                                    scheduler->value,
                                                    modifiers ? modifiers->value : nullptr,
                                                    std::move(*profile),
                                                    std::move(*policy));
        if (!value->value.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid native navigator");
        *output = value.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_navigator_destroy(BtsNavigator* navigator) {
    delete navigator;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_request(BtsNavigator* navigator,
                                 uint32_t kind,
                                 const BtsVec3* position,
                                 const BtsVec3* destinations,
                                 uint64_t count,
                                 const BtsNavigationMoveSettings* input,
                                 uint64_t* output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null request output");
    *output = 0;
    if (!navigator || !position || kind > BTS_NAVIGATOR_TRACK || !validBuffer(destinations, count)
        || (kind != BTS_NAVIGATOR_MOVE_THROUGH && count != 1))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigator request");
    return protect([&]() -> BtsNavigationStatus {
        auto config = settings(input);
        if (!config)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid move settings");
        std::optional<NavigationMoveRequestId> request;
        if (kind == BTS_NAVIGATOR_MOVE_TO)
            request = navigator->value.moveTo(
                convert(*position), convert(*destinations), std::move(*config));
        else if (kind == BTS_NAVIGATOR_TRACK)
            request = navigator->value.track(
                convert(*position), convert(*destinations), std::move(*config));
        else {
            std::vector<Vec3> points;
            points.reserve(static_cast<std::size_t>(count));
            for (const auto point : std::span(destinations, static_cast<std::size_t>(count)))
                points.push_back(convert(point));
            request = navigator->value.moveThrough(convert(*position), points, std::move(*config));
        }
        if (!request)
            return fail(BTS_NAVIGATION_NOT_READY,
                        "native navigator refused request; inspect state/events");
        *output = *request;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_update_target(BtsNavigator* navigator,
                                                                           const BtsVec3* target,
                                                                           uint32_t* accepted) {
    if (!target)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null tracked target");
    return mutate(navigator, accepted, [&](auto& value) {
        return value.updateTrackedTarget(convert(*target));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_append_destination(
    BtsNavigator* navigator, const BtsVec3* destination, uint32_t* accepted) {
    if (!destination)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null destination");
    return mutate(navigator, accepted, [&](auto& value) {
        return value.appendDestination(convert(*destination));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_look_target(BtsNavigator* navigator,
                                                                         const BtsVec3* target,
                                                                         uint32_t* accepted) {
    return mutate(navigator, accepted, [&](auto& value) {
        return value.setLookTarget(target ? std::optional{convert(*target)} : std::nullopt);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_stop(BtsNavigator* navigator,
                                                                  uint32_t* accepted) {
    return mutate(navigator, accepted, [](auto& value) { return value.stop(); });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_cancel(BtsNavigator* navigator,
                                                                    uint32_t* accepted) {
    return mutate(navigator, accepted, [](auto& value) { return value.cancel(); });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_reset(BtsNavigator* navigator) {
    if (!navigator)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null navigator");
    return protect([&] {
        navigator->value.reset();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_info(const BtsNavigator* navigator,
                                                                  BtsNavigatorInfo* output) {
    if (!navigator || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigator info");
    output->state = static_cast<uint32_t>(navigator->value.state());
    output->request = navigator->value.requestId();
    output->reserved = 0;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_update(BtsNavigator* navigator,
                                                                    const BtsMovementState* state,
                                                                    float delta_time,
                                                                    BtsNavigatorOutput* output) {
    if (!navigator || !validStructure(state, movementStateSize)
        || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigator update");
    return protect([&] {
        const auto frame = navigator->value.update(convertMovementState(*state), delta_time);
        output->state = static_cast<uint32_t>(frame.state);
        output->request = frame.request;
        output->movement = BTS_MOVEMENT_COMMAND_INIT;
        copyMovement(frame.movement, output->movement);
        output->destination = convert(frame.destination);
        output->destinations_remaining = frame.destinationsRemaining;
        output->replan_count = frame.replanCount;
        output->reserved = 0;
        output->reserved2 = 0;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_drain_events(BtsNavigator* navigator, BtsNavigatorEvents** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null events output");
    *output = nullptr;
    if (!navigator)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null navigator");
    return protect([&] {
        auto result = std::make_unique<BtsNavigatorEvents>();
        result->value = navigator->value.drainEvents();
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_navigator_events_destroy(BtsNavigatorEvents* events) {
    delete events;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_events_count(const BtsNavigatorEvents* events, uint64_t* count) {
    if (!events || !count)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid events count");
    *count = events->value.size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_navigator_event(const BtsNavigatorEvents* events,
                                                                   uint64_t index,
                                                                   BtsNavigationMoveEvent* output) {
    if (!events || !output || index >= events->value.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid event index");
    const auto& value = events->value[static_cast<std::size_t>(index)];
    *output = {static_cast<uint32_t>(value.type),
               static_cast<uint32_t>(value.pathStatus),
               value.request,
               convert(value.destination),
               0};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_navigator_event_message(const BtsNavigatorEvents* events,
                                       uint64_t index,
                                       char* output,
                                       uint64_t capacity,
                                       uint64_t* count) {
    if (!events || index >= events->value.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid event message index");
    return copyText(
        events->value[static_cast<std::size_t>(index)].message, output, capacity, count);
}
}
