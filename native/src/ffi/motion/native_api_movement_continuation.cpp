#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (reservation handle)
#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (controller handle)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/reservation/continuation/entry.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdint.h>
#include <utility>

struct RgnMovementContinuation {
    rgn::ReservedMovementContinuation value;
};
namespace {
using namespace rgn;
using namespace rgn::ffi_detail;
struct Members {
    const RgnMovementContinuationMember* data;
    std::shared_ptr<const NavigationReservations> table;
    std::uint64_t revision;
};
ReservedMovementMember member(const void* pointer, std::size_t index) {
    const auto& input = *static_cast<const Members*>(pointer);
    const auto& value = input.data[index];
    return {value.controller ? value.controller->value.get() : nullptr,
            NavigationReservationExecution{}
                .source(input.table)
                .owner(input.revision, value.identity)
                .body(value.radius, convert(value.center_offset)),
            convertMovementState(value.initial),
            value.intention_revision};
}
ReservedMovementObservation observation(const void* pointer, std::size_t index) {
    const auto& value = static_cast<const RgnMovementContinuationObservation*>(pointer)[index];
    return {value.identity, value.intention_revision, convertMovementState(value.state)};
}
void information(const MovementContinuationInfo& source, RgnMovementContinuationInfo& output) {
    RgnMovementContinuationInfo result = RGN_MOVEMENT_CONTINUATION_INFO_INIT;
    result.status = static_cast<RgnMovementContinuationStatus>(source.status);
    result.active = source.active ? 1U : 0U;
    result.identity = source.identity;
    result.members = source.members;
    result.controlled = source.controlled;
    result.steps = source.steps;
    result.next_seconds = source.nextSeconds;
    result.reservation.status = static_cast<std::uint32_t>(source.reservation.status);
    result.reservation.other_agent = source.reservation.otherAgent;
    result.reservation.seconds = source.reservation.seconds;
    output = result;
}
} // namespace
using namespace rgn;
using namespace rgn::ffi_detail;
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_continuation_capture(const RgnReservations* table,
                                  uint64_t revision,
                                  const RgnMovementContinuationMember* members,
                                  uint64_t count,
                                  float timeStep,
                                  const RgnExecutionControl* settings,
                                  RgnMovementContinuation** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null continuation output");
    *output = nullptr;
    if (!table || !table->value || (count && !members)
        || count > std::numeric_limits<std::size_t>::max() / sizeof(*members))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid continuation members");
    for (std::size_t i = 0; i < count; ++i)
        if (!validStructure(members + i, sizeof(*members))
            || !validStructure(&members[i].initial, movementStateSize)
            || (members[i].controller && !members[i].controller->value))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid continuation member structure");
    return protect([&]() -> RgnNavigationStatus {
        const auto control = executionControl(settings);
        if (!control)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid continuation control");
        const Members input{members, table->value, revision};
        auto value = motion_detail::MovementContinuationAccess::capture(
            {&input, static_cast<std::size_t>(count), &member}, timeStep, *control);
        auto owner = std::make_unique<RgnMovementContinuation>();
        owner->value = std::move(value);
        *output = owner.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_movement_continuation_destroy(RgnMovementContinuation* owner) {
    delete owner;
}
void RGN_NATIVE_CALL rgn_movement_continuation_revoke(RgnMovementContinuation* owner) {
    if (owner)
        owner->value.revoke();
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_movement_continuation_info(
    const RgnMovementContinuation* owner, RgnMovementContinuationInfo* output) {
    if (!owner || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid continuation info");
    information(owner->value.info(), *output);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_movement_continuation_step(RgnMovementContinuation* owner,
                               const RgnMovementContinuationObservation* observations,
                               uint64_t count,
                               RgnMovementContinuationStep* output,
                               uint64_t capacity,
                               RgnMovementContinuationInfo* info) {
    if (!owner || !validStructure(info, sizeof(*info)) || (count && !observations)
        || (capacity && !output)
        || count > std::numeric_limits<std::size_t>::max() / sizeof(*observations)
        || capacity > std::numeric_limits<std::size_t>::max() / sizeof(*output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid continuation step arrays");
    const auto required = owner->value.info().members;
    if (capacity < required)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "continuation output capacity");
    for (std::size_t i = 0; i < count; ++i)
        if (!validStructure(observations + i, sizeof(*observations))
            || !validStructure(&observations[i].state, movementStateSize))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "invalid continuation observation structure");
    for (std::size_t i = 0; i < required; ++i)
        if (!validStructure(output + i, sizeof(*output)))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid continuation output structure");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = motion_detail::MovementContinuationAccess::step(
            owner->value, {observations, static_cast<std::size_t>(count), &observation});
        if (result.status == MovementContinuationStatus::success) {
            const auto values = motion_detail::MovementContinuationAccess::steps(owner->value);
            for (std::size_t i = 0; i < values.size(); ++i) {
                RgnMovementContinuationStep value = RGN_MOVEMENT_CONTINUATION_STEP_INIT;
                value.identity = values[i].identity;
                value.controlled = values[i].controlled ? 1U : 0U;
                value.waiting = values[i].waiting ? 1U : 0U;
                copyMovement(values[i].movement, value.movement);
                copyMovementState(values[i].next, value.next);
                output[i] = value;
            }
        }
        information(result, *info);
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
