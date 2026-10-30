#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/query_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>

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

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnNavigator {
    std::shared_ptr<VolumeRegistry> world;
    std::shared_ptr<NavigationQueryScheduler> scheduler;
    std::shared_ptr<NavigationModifierSystem> modifiers;
    NavigationNavigator value;
    RgnNavigator(std::shared_ptr<VolumeRegistry> registry,
                 std::shared_ptr<NavigationQueryScheduler> workers,
                 std::shared_ptr<NavigationModifierSystem> changes,
                 NavigationAgentProfile agent,
                 MovementControllerSettings controller)
        : world(std::move(registry)), scheduler(std::move(workers)), modifiers(std::move(changes)),
          value(*world, *scheduler, std::move(agent), std::move(controller), modifiers.get()) {}
};
struct RgnNavigatorEvents {
    std::vector<NavigationMoveEvent> value;
};
namespace {
std::optional<NavigationMoveSettings> settings(const RgnNavigationMoveSettings* input) {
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
RgnNavigationStatus mutate(RgnNavigator* navigator, uint32_t* accepted, Operation&& operation) {
    if (!navigator || !accepted)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigator operation");
    return protect([&] {
        *accepted = operation(navigator->value) ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    });
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_create(const RgnNavigationWorld* world,
                                const RgnNavigationScheduler* scheduler,
                                const RgnNavigationModifiers* modifiers,
                                const RgnNavigationAgentProfile* agent,
                                const RgnMovementControllerSettings* controller,
                                RgnNavigator** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null navigator output");
    *output = nullptr;
    if (!world || !world->value || !scheduler || !scheduler->value
        || (modifiers && !modifiers->value))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigator services");
    return protect([&]() -> RgnNavigationStatus {
        auto profile = convertAgentProfile(agent);
        auto policy = convertMovementSettings(controller);
        if (!profile || !policy)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigator agent/controller");
        auto value = std::make_unique<RgnNavigator>(world->value,
                                                    scheduler->value,
                                                    modifiers ? modifiers->value : nullptr,
                                                    std::move(*profile),
                                                    std::move(*policy));
        if (!value->value.valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid native navigator");
        *output = value.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_navigator_destroy(RgnNavigator* navigator) {
    delete navigator;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_request(RgnNavigator* navigator,
                                 uint32_t kind,
                                 const RgnVec3* position,
                                 const RgnVec3* destinations,
                                 uint64_t count,
                                 const RgnNavigationMoveSettings* input,
                                 uint64_t* output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null request output");
    *output = 0;
    if (!navigator || !position || kind > RGN_NAVIGATOR_TRACK || !validBuffer(destinations, count)
        || (kind != RGN_NAVIGATOR_MOVE_THROUGH && count != 1))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigator request");
    return protect([&]() -> RgnNavigationStatus {
        auto config = settings(input);
        if (!config)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid move settings");
        std::optional<NavigationMoveRequestId> request;
        if (kind == RGN_NAVIGATOR_MOVE_TO)
            request = navigator->value.moveTo(
                convert(*position), convert(*destinations), std::move(*config));
        else if (kind == RGN_NAVIGATOR_TRACK)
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
            return fail(RGN_NAVIGATION_NOT_READY,
                        "native navigator refused request; inspect state/events");
        *output = *request;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_update_target(RgnNavigator* navigator,
                                                                           const RgnVec3* target,
                                                                           uint32_t* accepted) {
    if (!target)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null tracked target");
    return mutate(navigator, accepted, [&](auto& value) {
        return value.updateTrackedTarget(convert(*target));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_append_destination(
    RgnNavigator* navigator, const RgnVec3* destination, uint32_t* accepted) {
    if (!destination)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null destination");
    return mutate(navigator, accepted, [&](auto& value) {
        return value.appendDestination(convert(*destination));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_look_target(RgnNavigator* navigator,
                                                                         const RgnVec3* target,
                                                                         uint32_t* accepted) {
    return mutate(navigator, accepted, [&](auto& value) {
        return value.setLookTarget(target ? std::optional{convert(*target)} : std::nullopt);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_stop(RgnNavigator* navigator,
                                                                  uint32_t* accepted) {
    return mutate(navigator, accepted, [](auto& value) { return value.stop(); });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_cancel(RgnNavigator* navigator,
                                                                    uint32_t* accepted) {
    return mutate(navigator, accepted, [](auto& value) { return value.cancel(); });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_reset(RgnNavigator* navigator) {
    if (!navigator)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null navigator");
    return protect([&] {
        navigator->value.reset();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_info(const RgnNavigator* navigator,
                                                                  RgnNavigatorInfo* output) {
    if (!navigator || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigator info");
    output->state = static_cast<uint32_t>(navigator->value.state());
    output->request = navigator->value.requestId();
    output->reserved = 0;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_update(RgnNavigator* navigator,
                                                                    const RgnMovementState* state,
                                                                    float delta_time,
                                                                    RgnNavigatorOutput* output) {
    if (!navigator || !validStructure(state, movementStateSize)
        || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigator update");
    return protect([&] {
        const auto frame = navigator->value.update(convertMovementState(*state), delta_time);
        output->state = static_cast<uint32_t>(frame.state);
        output->request = frame.request;
        output->movement = RGN_MOVEMENT_COMMAND_INIT;
        copyMovement(frame.movement, output->movement);
        output->destination = convert(frame.destination);
        output->destinations_remaining = frame.destinationsRemaining;
        output->replan_count = frame.replanCount;
        output->reserved = 0;
        output->reserved2 = 0;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_drain_events(RgnNavigator* navigator, RgnNavigatorEvents** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null events output");
    *output = nullptr;
    if (!navigator)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null navigator");
    return protect([&] {
        auto result = std::make_unique<RgnNavigatorEvents>();
        result->value = navigator->value.drainEvents();
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_navigator_events_destroy(RgnNavigatorEvents* events) {
    delete events;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_events_count(const RgnNavigatorEvents* events, uint64_t* count) {
    if (!events || !count)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid events count");
    *count = events->value.size();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_navigator_event(const RgnNavigatorEvents* events,
                                                                   uint64_t index,
                                                                   RgnNavigationMoveEvent* output) {
    if (!events || !output || index >= events->value.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid event index");
    const auto& value = events->value[static_cast<std::size_t>(index)];
    *output = {static_cast<uint32_t>(value.type),
               static_cast<uint32_t>(value.pathStatus),
               value.request,
               convert(value.destination),
               0};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_navigator_event_message(const RgnNavigatorEvents* events,
                                       uint64_t index,
                                       char* output,
                                       uint64_t capacity,
                                       uint64_t* count) {
    if (!events || index >= events->value.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid event message index");
    return copyText(
        events->value[static_cast<std::size_t>(index)].message, output, capacity, count);
}
}
