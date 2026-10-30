#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"

#define CHECK(value)                                                                               \
    do {                                                                                           \
        if (!(value)) {                                                                            \
            RGN_TEST_CHECK_FAILURE(stderr, #value);                                                \
            ok = 0;                                                                                \
            goto done;                                                                             \
        }                                                                                          \
    } while (0)
int main(void) {
    int ok = 1;
    RgnNavigationVolume* volume = NULL;
    RgnNavigationEngine* engine = NULL;
    RgnMotionPlan* plan = NULL;
    RgnMovementController *source = NULL, *copy = NULL, *empty = NULL;
    RgnPreparedMovement* prepared = NULL;
    RgnRetainedBudget *budget = NULL, *zero = NULL;
    RgnCancellationToken* cancellation = NULL;
    RgnTimedPoint* points = NULL;
    RgnNavigationVolumeCreateInfo world = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    world.bounds = (RgnAabb){{0, 0, 0}, {4, 4, 4}};
    world.voxel_size = 1;
    world.maximum_voxels = 64;
    CHECK(rgn_navigation_volume_create(&world, &volume) == RGN_NAVIGATION_SUCCESS);
    RgnNavigationEngineCreateInfo engine_settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    CHECK(rgn_navigation_engine_create(&engine_settings, &engine) == RGN_NAVIGATION_SUCCESS);
    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    CHECK(rgn_navigation_engine_add_volume(engine, volume, &region) == RGN_NAVIGATION_SUCCESS);
    const uint64_t domain = RGN_NAVIGATION_DOMAIN_VOLUME;
    RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    profile.domains = &domain;
    profile.domain_count = 1;
    RgnMovementControllerSettings settings = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    settings.motion_plan.smoothing.mode = RGN_SMOOTHING_LINEAR;
    RgnNavigationEngineHandle agent = RGN_NAVIGATION_ENGINE_HANDLE_INVALID;
    CHECK(rgn_navigation_engine_agent_create(engine, &profile, &settings, &agent)
          == RGN_NAVIGATION_SUCCESS);
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = (RgnVec3){.5F, 1.5F, 1.5F};
    query.goal = (RgnVec3){3.5F, 1.5F, 1.5F};
    RgnNavigationEngineStartInfo started = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    CHECK(rgn_navigation_engine_navigate_query(engine, &agent, &query, &started)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_navigation_engine_get_motion_plan(engine, &agent, &plan) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_controller_create(&profile, &settings, &source) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_controller_set_motion_plan(source, plan) == RGN_NAVIGATION_SUCCESS);
    rgn_motion_plan_destroy(plan);
    plan = NULL;
    rgn_navigation_engine_destroy(engine);
    engine = NULL;
    rgn_navigation_volume_destroy(volume);
    volume = NULL;
    CHECK(rgn_navigation_retained_budget_create(1048576, &budget) == RGN_NAVIGATION_SUCCESS);
    RgnExecutionControl execution = RGN_EXECUTION_CONTROL_INIT;
    execution.memory_budget = budget;
    RgnMotionScheduleSettings schedule = RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    schedule.time_step = .05F;
    schedule.maximum_steps = 2000;
    schedule.goal_hold_seconds = 0;
    const RgnMovementPredictionMode modes[] = {RGN_MOVEMENT_PREDICTION_TRACKING,
                                               RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX};
    RgnMovementPreparationSettings request = RGN_MOVEMENT_PREPARATION_SETTINGS_INIT;
    request.modes = modes;
    request.mode_count = 2;
    request.schedule = &schedule;
    request.control = &execution;
    RgnMovementState initial = RGN_MOVEMENT_STATE_INIT;
    initial.position = query.start;
    CHECK(rgn_movement_controller_prepare(source, &initial, &request, &prepared)
          == RGN_NAVIGATION_SUCCESS);
    RgnMovementPreparationInfo info = RGN_MOVEMENT_PREPARATION_INFO_INIT;
    CHECK(rgn_movement_preparation_info(prepared, &info) == RGN_NAVIGATION_SUCCESS);
    CHECK(info.status == RGN_MOVEMENT_PREPARATION_SUCCESS && info.attempts == 1
          && info.has_selected_mode && info.selected_mode == RGN_MOVEMENT_PREDICTION_TRACKING
          && info.point_count > 1 && info.physical_steps == info.forecast_steps);
    uint64_t count = 0;
    CHECK(rgn_movement_preparation_points(prepared, NULL, 0, &count) == RGN_NAVIGATION_SUCCESS
          && count == info.point_count);
    points = (RgnTimedPoint*)calloc((size_t)count, sizeof(*points));
    CHECK(points != NULL);
    points[0].position.x = -99;
    CHECK(rgn_movement_preparation_points(prepared, points, count - 1, &count)
              == RGN_NAVIGATION_BUDGET_EXCEEDED
          && count == info.point_count && points[0].position.x == -99);
    CHECK(rgn_movement_preparation_points(prepared, points, count, &count)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(points[0].position.x == initial.position.x
          && points[count - 1].position.x == info.terminal.position.x);
    CHECK(rgn_movement_preparation_controller(prepared, &copy) == RGN_NAVIGATION_SUCCESS
          && copy != NULL);
    rgn_movement_preparation_destroy(prepared);
    prepared = NULL;
    RgnMovementCommand command = RGN_MOVEMENT_COMMAND_INIT;
    CHECK(rgn_movement_controller_update(copy, &initial, schedule.time_step, &command)
              == RGN_NAVIGATION_SUCCESS
          && command.valid);
    RgnRetainedBudgetInfo usage = {
        sizeof(RgnRetainedBudgetInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0};
    CHECK(rgn_navigation_retained_budget_info(budget, &usage) == RGN_NAVIGATION_SUCCESS
          && usage.used_bytes > 0);
    rgn_movement_controller_destroy(copy);
    copy = NULL;
    CHECK(rgn_navigation_retained_budget_info(budget, &usage) == RGN_NAVIGATION_SUCCESS
          && usage.used_bytes == 0);
    CHECK(rgn_navigation_retained_budget_create(0, &zero) == RGN_NAVIGATION_SUCCESS);
    execution.memory_budget = zero;
    CHECK(rgn_movement_controller_prepare(source, &initial, &request, &prepared)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_preparation_info(prepared, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_PREPARATION_BUDGET_EXCEEDED && !info.point_count
          && !info.attempts);
    CHECK(rgn_movement_preparation_controller(prepared, &copy) == RGN_NAVIGATION_NOT_READY
          && copy == NULL);
    rgn_movement_preparation_destroy(prepared);
    prepared = NULL;
    execution.memory_budget = budget;
    CHECK(rgn_navigation_cancellation_create(&cancellation) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_navigation_cancellation_cancel(cancellation) == RGN_NAVIGATION_SUCCESS);
    execution.cancellation = cancellation;
    CHECK(rgn_movement_controller_prepare(source, &initial, &request, &prepared)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_preparation_info(prepared, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_PREPARATION_CANCELLED && !info.physical_steps
          && !info.attempts);
    rgn_movement_preparation_destroy(prepared);
    prepared = NULL;
    execution.cancellation = NULL;
    const RgnMovementPredictionMode unknown[] = {99};
    request.modes = unknown;
    request.mode_count = 1;
    CHECK(rgn_movement_controller_prepare(source, &initial, &request, &prepared)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_preparation_info(prepared, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_PREPARATION_INVALID_REQUEST && !info.attempts);
    rgn_movement_preparation_destroy(prepared);
    prepared = NULL;
    request.modes = modes;
    request.mode_count = 2;
    CHECK(rgn_movement_controller_create(&profile, &settings, &empty) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_controller_prepare(empty, &initial, &request, &prepared)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_preparation_info(prepared, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_PREPARATION_UNSUPPORTED_PLAN);
done:
    free(points);
    rgn_movement_preparation_destroy(prepared);
    rgn_movement_controller_destroy(copy);
    rgn_movement_controller_destroy(source);
    rgn_movement_controller_destroy(empty);
    rgn_motion_plan_destroy(plan);
    rgn_navigation_engine_destroy(engine);
    rgn_navigation_volume_destroy(volume);
    rgn_navigation_cancellation_destroy(cancellation);
    rgn_navigation_retained_budget_destroy(budget);
    rgn_navigation_retained_budget_destroy(zero);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
