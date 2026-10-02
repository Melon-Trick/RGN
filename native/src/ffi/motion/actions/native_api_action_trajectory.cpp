#include <rgn/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque reservation handle)
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_action_trajectory_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/motion/actions/native_api_action_shared.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/motion/native_api_schedule_shared.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/actions/navigation_action_schedule.h>
#include <rgn/motion/actions/navigation_action_trajectory.h>
#include <rgn/motion/actions/navigation_reserved_action.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
using namespace rgn;
using namespace rgn::ffi_detail;
RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_create(const RgnMotionPlanActionInfo* action,
                             const RgnVec3* guide,
                             uint64_t maximumGuidePoints,
                             RgnActionTrajectory** output,
                             float* duration) {
    if (output)
        *output = nullptr;
    if (!validStructure(action, sizeof(*action)) || !output || !duration

        || action->guide_point_count > std::numeric_limits<std::size_t>::max()
        || maximumGuidePoints > std::numeric_limits<std::size_t>::max()
        || (action->guide_point_count && !guide))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action trajectory input");
    if (action->guide_point_count > maximumGuidePoints)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "action trajectory guide budget exceeded");
    if (action->motion == RGN_NAVIGATION_TRANSITION_UNCONSTRAINED)
        return fail(RGN_NAVIGATION_NOT_SUPPORTED,
                    "unconstrained action requires a host trajectory");
    return protect([&]() -> RgnNavigationStatus {
        auto constraint = readActionConstraint(
            *action, std::span{guide, static_cast<std::size_t>(action->guide_point_count)});
        if (!constraint)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action envelope");
        auto value = makeActionTrajectory(convert(action->takeoff),
                                          convert(action->landing),
                                          *constraint,
                                          static_cast<std::size_t>(maximumGuidePoints));
        if (!value)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "unsupported or infeasible action trajectory");
        auto handle = std::make_unique<RgnActionTrajectory>();
        handle->value = std::move(value);
        *duration = handle->value->duration();
        *output = handle.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_advance(const RgnActionTrajectory* trajectory,
                              float elapsed,
                              float deltaTime,
                              RgnMovementState* output,
                              float* nextElapsed) {
    if (!trajectory || !trajectory->value || !validStructure(output, sizeof(*output))
        || !nextElapsed)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action advance output");
    return protect([&]() -> RgnNavigationStatus {
        const auto next = advanceActionTrajectory(*trajectory->value, elapsed, deltaTime);
        if (!next)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action advance");
        copyMovementState(next->state, *output);
        *nextElapsed = next->elapsedSeconds;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_schedule(const RgnActionTrajectory* trajectory,
                               float elapsed,
                               const RgnMotionScheduleSettings* settings,
                               RgnTimedPoint* points,
                               uint64_t capacity,
                               uint64_t* count,
                               RgnMovementState* terminal,
                               uint64_t* steps,
                               uint32_t* status) {
    const auto config = motionScheduleSettings(settings);
    if (!trajectory || !trajectory->value || !config || !count || !steps || !status
        || !validStructure(terminal, sizeof(*terminal)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action preview");
    if (!points || capacity < config->maximumSteps + 2)
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "action preview capacity");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = buildActionSchedule(*trajectory->value, elapsed, *config);
        *count = result.points.size();
        *steps = result.steps;
        *status = static_cast<uint32_t>(result.status);
        for (std::size_t i = 0; i < result.points.size(); ++i)
            points[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
        copyMovementState(result.terminal, *terminal);
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_action_trajectory_destroy(RgnActionTrajectory* trajectory) {
    delete trajectory;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_action_trajectory_sample(
    const RgnActionTrajectory* trajectory, float seconds, RgnMovementState* output) {
    if (!trajectory || !trajectory->value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action trajectory sample");
    return protect([&]() -> RgnNavigationStatus {
        const auto state = trajectory->value->sample(seconds);
        if (!state)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "action time outside trajectory");
        copyMovementState(*state, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_action_trajectory_reserved_step(const RgnActionTrajectory* trajectory,
                                    float elapsed,
                                    const RgnReservations* table,
                                    uint64_t revision,
                                    uint64_t identity,
                                    float radius,
                                    const RgnVec3* offset,
                                    const RgnMovementState* observed,
                                    float dt,
                                    RgnMovementState* state,
                                    float* nextElapsed,
                                    RgnReservationConflict* conflict) {
    if (!trajectory || !trajectory->value || !table || !table->value || !offset
        || !validStructure(observed, sizeof(*observed)) || !validStructure(state, sizeof(*state))
        || !nextElapsed || !validStructure(conflict, sizeof(*conflict)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reserved action input");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = executeReservedAction(*trajectory->value,
                                                  elapsed,
                                                  NavigationReservationExecution{}
                                                      .source(table->value)
                                                      .owner(revision, identity)
                                                      .body(radius, convert(*offset)),
                                                  convertMovementState(*observed),
                                                  dt);
        *conflict = {sizeof(RgnReservationConflict),
                     1,
                     static_cast<uint32_t>(result.reservation.status),
                     0,
                     result.reservation.otherAgent,
                     result.reservation.seconds};
        if (result.step) {
            copyMovementState(result.step->state, *state);
            *nextElapsed = result.step->elapsedSeconds;
        }
        return RGN_NAVIGATION_SUCCESS;
    });
}
