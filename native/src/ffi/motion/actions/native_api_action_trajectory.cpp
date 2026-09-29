#include <beyond_the_stars/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque reservation handle)
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/actions/native_action_trajectory_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/motion/actions/native_api_action_shared.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/motion/native_api_schedule_shared.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/actions/navigation_action_schedule.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/actions/navigation_reserved_action.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_create(const BtsMotionPlanActionInfo* action,
                             const BtsVec3* guide,
                             uint64_t maximumGuidePoints,
                             BtsActionTrajectory** output,
                             float* duration) {
    if (output)
        *output = nullptr;
    if (!validStructure(action, sizeof(*action)) || !output || !duration

        || action->guide_point_count > std::numeric_limits<std::size_t>::max()
        || maximumGuidePoints > std::numeric_limits<std::size_t>::max()
        || (action->guide_point_count && !guide))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action trajectory input");
    if (action->guide_point_count > maximumGuidePoints)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "action trajectory guide budget exceeded");
    if (action->motion == BTS_NAVIGATION_TRANSITION_UNCONSTRAINED)
        return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                    "unconstrained action requires a host trajectory");
    return protect([&]() -> BtsNavigationStatus {
        auto constraint = readActionConstraint(
            *action, std::span{guide, static_cast<std::size_t>(action->guide_point_count)});
        if (!constraint)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action envelope");
        auto value = makeActionTrajectory(convert(action->takeoff),
                                          convert(action->landing),
                                          *constraint,
                                          static_cast<std::size_t>(maximumGuidePoints));
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "unsupported or infeasible action trajectory");
        auto handle = std::make_unique<BtsActionTrajectory>();
        handle->value = std::move(value);
        *duration = handle->value->duration();
        *output = handle.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_advance(const BtsActionTrajectory* trajectory,
                              float elapsed,
                              float deltaTime,
                              BtsMovementState* output,
                              float* nextElapsed) {
    if (!trajectory || !trajectory->value || !validStructure(output, sizeof(*output))
        || !nextElapsed)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action advance output");
    return protect([&]() -> BtsNavigationStatus {
        const auto next = advanceActionTrajectory(*trajectory->value, elapsed, deltaTime);
        if (!next)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action advance");
        copyMovementState(next->state, *output);
        *nextElapsed = next->elapsedSeconds;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_schedule(const BtsActionTrajectory* trajectory,
                               float elapsed,
                               const BtsMotionScheduleSettings* settings,
                               BtsTimedPoint* points,
                               uint64_t capacity,
                               uint64_t* count,
                               BtsMovementState* terminal,
                               uint64_t* steps,
                               uint32_t* status) {
    const auto config = motionScheduleSettings(settings);
    if (!trajectory || !trajectory->value || !config || !count || !steps || !status
        || !validStructure(terminal, sizeof(*terminal)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action preview");
    if (!points || capacity < config->maximumSteps + 2)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "action preview capacity");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = buildActionSchedule(*trajectory->value, elapsed, *config);
        *count = result.points.size();
        *steps = result.steps;
        *status = static_cast<uint32_t>(result.status);
        for (std::size_t i = 0; i < result.points.size(); ++i)
            points[i] = {convert(result.points[i].position), 0, result.points[i].seconds};
        copyMovementState(result.terminal, *terminal);
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_action_trajectory_destroy(BtsActionTrajectory* trajectory) {
    delete trajectory;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_sample(
    const BtsActionTrajectory* trajectory, float seconds, BtsMovementState* output) {
    if (!trajectory || !trajectory->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action trajectory sample");
    return protect([&]() -> BtsNavigationStatus {
        const auto state = trajectory->value->sample(seconds);
        if (!state)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "action time outside trajectory");
        copyMovementState(*state, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_reserved_step(const BtsActionTrajectory* trajectory,
                                    float elapsed,
                                    const BtsReservations* table,
                                    uint64_t revision,
                                    uint64_t identity,
                                    float radius,
                                    const BtsVec3* offset,
                                    const BtsMovementState* observed,
                                    float dt,
                                    BtsMovementState* state,
                                    float* nextElapsed,
                                    BtsReservationConflict* conflict) {
    if (!trajectory || !trajectory->value || !table || !table->value || !offset
        || !validStructure(observed, sizeof(*observed)) || !validStructure(state, sizeof(*state))
        || !nextElapsed || !validStructure(conflict, sizeof(*conflict)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reserved action input");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = executeReservedAction(*trajectory->value,
                                                  elapsed,
                                                  NavigationReservationExecution{}
                                                      .source(table->value)
                                                      .owner(revision, identity)
                                                      .body(radius, convert(*offset)),
                                                  convertMovementState(*observed),
                                                  dt);
        *conflict = {sizeof(BtsReservationConflict),
                     1,
                     static_cast<uint32_t>(result.reservation.status),
                     0,
                     result.reservation.otherAgent,
                     result.reservation.seconds};
        if (result.step) {
            copyMovementState(result.step->state, *state);
            *nextElapsed = result.step->elapsedSeconds;
        }
        return BTS_NAVIGATION_SUCCESS;
    });
}
