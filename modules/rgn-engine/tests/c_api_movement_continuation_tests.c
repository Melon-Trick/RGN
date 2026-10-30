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

/* Installed C11 ABI only. A real native forecast, a delayed mover and one fixed
 * occupation exercise capture ownership and complete-frame publication. */
int main(void) {
    int ok = 1;
    RgnNavigationVolume* volume = NULL;
    RgnNavigationEngine* engine = NULL;
    RgnMotionPlan* plan = NULL;
    RgnMovementController* source = NULL;
    RgnPreparedMovement* prepared = NULL;
    RgnReservations* table = NULL;
    RgnMovementContinuation* owner = NULL;
    RgnRetainedBudget *budget = NULL, *zero = NULL;
    RgnCancellationToken* token = NULL;
    RgnTimedPoint* points = NULL;
    const float dt = .03125F;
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
    profile.radius = .1F;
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

    RgnMotionScheduleSettings schedule = RGN_MOTION_SCHEDULE_SETTINGS_INIT;
    schedule.time_step = dt;
    schedule.maximum_steps = 2048;
    schedule.goal_hold_seconds = 0;
    const RgnMovementPredictionMode mode = RGN_MOVEMENT_PREDICTION_TRACKING;
    RgnMovementPreparationSettings request = RGN_MOVEMENT_PREPARATION_SETTINGS_INIT;
    request.modes = &mode;
    request.mode_count = 1;
    request.schedule = &schedule;
    RgnMovementState initial = RGN_MOVEMENT_STATE_INIT;
    initial.position = query.start;
    CHECK(rgn_movement_controller_prepare(source, &initial, &request, &prepared)
          == RGN_NAVIGATION_SUCCESS);
    RgnMovementPreparationInfo forecast = RGN_MOVEMENT_PREPARATION_INFO_INIT;
    CHECK(rgn_movement_preparation_info(prepared, &forecast) == RGN_NAVIGATION_SUCCESS);
    CHECK(forecast.status == RGN_MOVEMENT_PREPARATION_SUCCESS && forecast.point_count > 1);
    const uint64_t count = forecast.point_count;
    points = calloc((size_t)(count + 2), sizeof(*points));
    CHECK(points != NULL);
    uint64_t copied = 0;
    CHECK(rgn_movement_preparation_points(prepared, points + 1, count, &copied)
              == RGN_NAVIGATION_SUCCESS
          && copied == count);
    points[0].position = initial.position;
    const double departure = 4 * (double)dt;
    for (uint64_t i = 1; i <= count; ++i)
        points[i].seconds += departure;
    const uint64_t ticks = forecast.forecast_steps + 5;
    const double horizon = (double)(ticks + 1) * (double)dt;
    points[count + 1] = points[count];
    points[count + 1].seconds = horizon;
    const RgnTimedPoint fixed[] = {{{.5F, 2.5F, 1.5F}, 0, 0}, {{.5F, 2.5F, 1.5F}, 0, horizon}};
    RgnReservationSettings limits = RGN_RESERVATION_SETTINGS_INIT;
    limits.maximum_agents = 2;
    limits.maximum_points = count + 4;
    CHECK(rgn_navigation_reservations_create(&limits, &table) == RGN_NAVIGATION_SUCCESS);
    uint32_t clock = 0;
    CHECK(rgn_navigation_reservations_advance(table, 1, 0, &clock) == RGN_NAVIGATION_SUCCESS
          && clock == RGN_RESERVATION_SUCCESS);
    const RgnReservationRequest tracks[] = {{11, .2F, 0, points, count + 2},
                                            {22, .2F, 0, fixed, 2}};
    RgnReservationConflict conflict = RGN_RESERVATION_CONFLICT_INIT;
    CHECK(rgn_navigation_reservations_reserve_all(table, 1, tracks, 2, &conflict)
              == RGN_NAVIGATION_SUCCESS
          && conflict.status == RGN_RESERVATION_SUCCESS);
    RgnMovementContinuationMember members[] = {RGN_MOVEMENT_CONTINUATION_MEMBER_INIT,
                                               RGN_MOVEMENT_CONTINUATION_MEMBER_INIT};
    members[0].identity = 11;
    members[0].intention_revision = 7;
    members[0].controller = source;
    members[0].initial = initial;
    members[0].radius = .2F;
    members[1].identity = 22;
    members[1].intention_revision = 9;
    members[1].initial.position = fixed[0].position;
    members[1].radius = .2F;
    RgnMovementContinuationInfo info = RGN_MOVEMENT_CONTINUATION_INFO_INIT;
    RgnExecutionControl control = RGN_EXECUTION_CONTROL_INIT;
    CHECK(rgn_navigation_retained_budget_create(0, &zero) == RGN_NAVIGATION_SUCCESS);
    control.memory_budget = zero;
    CHECK(rgn_movement_continuation_capture(table, 1, members, 2, dt, &control, &owner)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_continuation_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_CONTINUATION_BUDGET_EXCEEDED && !info.active);
    rgn_movement_continuation_destroy(owner);
    owner = NULL;
    CHECK(rgn_navigation_cancellation_create(&token) == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_navigation_cancellation_cancel(token) == RGN_NAVIGATION_SUCCESS);
    control.cancellation = token;
    CHECK(rgn_movement_continuation_capture(table, 1, members, 2, dt, &control, &owner)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_continuation_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_CONTINUATION_CANCELLED);
    rgn_movement_continuation_destroy(owner);
    owner = NULL;
    control.cancellation = NULL;
    CHECK(rgn_navigation_retained_budget_create(1048576, &budget) == RGN_NAVIGATION_SUCCESS);
    control.memory_budget = budget;
    CHECK(rgn_movement_continuation_capture(table, 1, members, 2, dt, &control, &owner)
          == RGN_NAVIGATION_SUCCESS);
    CHECK(rgn_movement_continuation_info(owner, &info) == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_CONTINUATION_READY && info.active && info.members == 2
          && info.controlled == 1);
    rgn_movement_controller_destroy(source);
    source = NULL;
    rgn_movement_preparation_destroy(prepared);
    prepared = NULL;
    RgnRetainedBudgetInfo usage = {
        sizeof(RgnRetainedBudgetInfo), RGN_NATIVE_STRUCT_VERSION_1, 0, 0};
    CHECK(rgn_navigation_retained_budget_info(budget, &usage) == RGN_NAVIGATION_SUCCESS
          && usage.used_bytes > 0);
    const uint64_t retained = usage.used_bytes;
    RgnMovementContinuationObservation observations[] = {
        RGN_MOVEMENT_CONTINUATION_OBSERVATION_INIT, RGN_MOVEMENT_CONTINUATION_OBSERVATION_INIT};
    observations[0].identity = 22;
    observations[0].intention_revision = 9;
    observations[0].state = members[1].initial;
    observations[1].identity = 11;
    observations[1].intention_revision = 7;
    observations[1].state = initial;
    RgnMovementContinuationStep output[] = {RGN_MOVEMENT_CONTINUATION_STEP_INIT,
                                            RGN_MOVEMENT_CONTINUATION_STEP_INIT};
    output[0].identity = 999;
    output[1].identity = 999;
    CHECK(rgn_movement_continuation_step(owner, observations, 2, output, 1, &info)
              == RGN_NAVIGATION_BUDGET_EXCEEDED
          && output[0].identity == 999);
    observations[1].identity = 22;
    CHECK(rgn_movement_continuation_step(owner, observations, 2, output, 2, &info)
              == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_CONTINUATION_INVALID_REQUEST && info.active && !info.steps
          && output[1].identity == 999);
    observations[1].identity = 11;
    uint64_t waits = 0;
    for (uint64_t frame = 0; frame < ticks; ++frame) {
        CHECK(rgn_navigation_reservations_advance(table, 1, info.next_seconds, &clock)
                  == RGN_NAVIGATION_SUCCESS
              && clock == RGN_RESERVATION_SUCCESS);
        CHECK(rgn_movement_continuation_step(owner, observations, 2, output, 2, &info)
              == RGN_NAVIGATION_SUCCESS);
        CHECK(info.status == RGN_MOVEMENT_CONTINUATION_SUCCESS && info.active
              && info.steps == frame + 1);
        CHECK(output[0].identity == 11 && output[0].controlled && output[0].movement.valid
              && output[1].identity == 22 && !output[1].controlled && !output[1].movement.valid);
        observations[1].state = output[0].next;
        observations[0].state = output[1].next;
        waits += output[0].waiting;
        CHECK(rgn_navigation_retained_budget_info(budget, &usage) == RGN_NAVIGATION_SUCCESS
              && usage.used_bytes == retained);
    }
    CHECK(waits >= 4 && output[0].movement.reached_path_end && output[0].next.velocity.x == 0
          && output[0].next.position.x == forecast.terminal.position.x);
    rgn_movement_continuation_revoke(owner);
    output[0].identity = 999;
    output[1].identity = 999;
    CHECK(rgn_movement_continuation_step(owner, observations, 2, output, 2, &info)
              == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_CONTINUATION_REVOKED && !info.active
          && output[0].identity == 999 && output[1].identity == 999);
    rgn_movement_continuation_destroy(owner);
    owner = NULL;
    CHECK(rgn_navigation_retained_budget_info(budget, &usage) == RGN_NAVIGATION_SUCCESS
          && usage.used_bytes == 0);
    printf("C continuation: %llu complete frames, %llu waits, %llu retained bytes, stable frame "
           "ledger\n",
           (unsigned long long)ticks,
           (unsigned long long)waits,
           (unsigned long long)retained);
    const double base = 0x1p50;
    CHECK(rgn_navigation_reservations_advance(table, 2, base, &clock) == RGN_NAVIGATION_SUCCESS
          && clock == RGN_RESERVATION_SUCCESS);
    const RgnTimedPoint late[] = {{fixed[0].position, 0, base}, {fixed[0].position, 0, base + .5}};
    CHECK(rgn_navigation_reservations_reserve(table, 2, 22, .2F, late, 2, &conflict)
              == RGN_NAVIGATION_SUCCESS
          && conflict.status == RGN_RESERVATION_SUCCESS);
    CHECK(rgn_movement_continuation_capture(table, 2, members + 1, 1, .3F, &control, &owner)
          == RGN_NAVIGATION_SUCCESS);
    output[0].identity = 999;
    CHECK(rgn_movement_continuation_step(owner, observations, 1, output, 1, &info)
              == RGN_NAVIGATION_SUCCESS
          && info.status == RGN_MOVEMENT_CONTINUATION_UNSUPPORTED_CAPABILITY && !info.active
          && info.steps == 0 && output[0].identity == 999);
done:
    free(points);
    rgn_movement_continuation_destroy(owner);
    rgn_navigation_reservations_destroy(table);
    rgn_movement_preparation_destroy(prepared);
    rgn_movement_controller_destroy(source);
    rgn_motion_plan_destroy(plan);
    rgn_navigation_engine_destroy(engine);
    rgn_navigation_volume_destroy(volume);
    rgn_navigation_retained_budget_destroy(budget);
    rgn_navigation_retained_budget_destroy(zero);
    rgn_navigation_cancellation_destroy(token);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
