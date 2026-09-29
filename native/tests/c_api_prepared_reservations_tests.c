#include <beyond_the_stars/configuration_defaults.h>
#include <beyond_the_stars/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"
int main(void) {
    int ok = 1;
    BtsReservationSettings settings = BTS_RESERVATION_SETTINGS_INIT;
    settings.maximum_points = 128;
    settings.delay_step_seconds = .25;
    settings.maximum_delay_steps = 32;
    BtsReservations* table = NULL;
    bts_test_accumulate(
        &ok, bts_navigation_reservations_create(&settings, &table) == BTS_NAVIGATION_SUCCESS);
    uint32_t status = UINT32_MAX;
    bts_test_accumulate(&ok,
                        bts_navigation_reservations_advance(table, 1, 0, &status)
                                == BTS_NAVIGATION_SUCCESS
                            && status == BTS_RESERVATION_SUCCESS);
    BtsMovementState observed[2] = {BTS_MOVEMENT_STATE_INIT, BTS_MOVEMENT_STATE_INIT};
    observed[0].position = (BtsVec3){-2, 0, 0};
    observed[1].position = (BtsVec3){0, -2, 0};
    BtsTimedPoint points[2][3] = {{{{-2, 0, 0}, 0, 0}, {{2, 0, 0}, 0, 4}, {{2, 0, 0}, 0, 5}},
                                  {{{0, -2, 0}, 0, 0}, {{0, 2, 0}, 0, 4}, {{0, 2, 0}, 0, 5}}};
    BtsReservationRecoverySchedule schedules[2] = {{0, 3, 16, BTS_MOVEMENT_STATE_INIT},
                                                   {0, 3, 16, BTS_MOVEMENT_STATE_INIT}};
    schedules[0].terminal.position = points[0][2].position;
    schedules[1].terminal.position = points[1][2].position;
    BtsPreparedReservation agents[2] = {
        {{1, 1, .4f, {0, 0, 0}}, &observed[0], &schedules[0], points[0], 3, 0, 0},
        {{1, 2, .4f, {0, 0, 0}}, &observed[1], &schedules[1], points[1], 3, 0, 0}};
    BtsReservationRecoverySettings config = BTS_RESERVATION_RECOVERY_SETTINGS_INIT;
    config.time_step = .25f;
    config.tracking_margin = 0;
    config.maximum_steps = 64;
    config.maximum_points = 128;
    config.maximum_agents = 2;
    config.goal_hold_seconds = 1;
    config.delay_departure = 1;
    config.maximum_priority_orders = 2;
    BtsReservationRecoverySchedule outputSchedules[2];
    BtsTimedPoint outputPoints[128];
    BtsReservationRecoveryInfo info = BTS_RESERVATION_RECOVERY_INFO_INIT;
    BtsReservationRecoveryBuffer output = BTS_RESERVATION_RECOVERY_BUFFER_INIT;
    output.schedules = outputSchedules;
    output.schedule_capacity = 2;
    output.points = outputPoints;
    output.point_capacity = 128;
    output.info = &info;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_NO_PATH);
    agents[0].can_wait = agents[1].can_wait = 1;
    /* CBS preview executes the native search but does not publish its schedules. */
    BtsReservationCbsSettings cbs = BTS_RESERVATION_CBS_SETTINGS_INIT;
    config.algorithm = BTS_RESERVATION_ALGORITHM_CBS;
    config.cbs_settings = &cbs;
    bts_test_accumulate(&ok,
                        bts_reservations_preview_cbs(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_SUCCESS && info.point_count > 6);
    BtsReservationInfo empty = BTS_RESERVATION_INFO_INIT;
    bts_test_accumulate(&ok,
                        bts_navigation_reservations_info(table, &empty) == BTS_NAVIGATION_SUCCESS
                            && empty.agents == 0 && empty.points == 0);
    BtsCancellationToken* token = NULL;
    BtsExecutionControl execution = BTS_EXECUTION_CONTROL_INIT;
    bts_test_accumulate(&ok, bts_navigation_cancellation_create(&token) == BTS_NAVIGATION_SUCCESS);
    bts_test_accumulate(&ok, bts_navigation_cancellation_cancel(token) == BTS_NAVIGATION_SUCCESS);
    execution.cancellation = token;
    cbs.execution = &execution;
    bts_test_accumulate(&ok,
                        bts_reservations_preview_cbs(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_CANCELLED && info.point_count == 0);
    cbs.struct_size = 40; /* Published ABI1.116 prefix must ignore the appended control. */
    bts_test_accumulate(&ok,
                        bts_reservations_preview_cbs(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_SUCCESS);
    cbs.struct_size = 44; /* A partial pointer tail is never dereferenced. */
    bts_test_accumulate(&ok,
                        bts_reservations_preview_cbs(table, agents, 2, &config, &output)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    cbs.struct_size = sizeof(cbs);
    execution.cancellation = NULL;
    execution.maximum_seconds = 1e-300;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_TIMED_OUT && info.point_count == 0);
    bts_test_accumulate(&ok,
                        bts_navigation_reservations_info(table, &empty) == BTS_NAVIGATION_SUCCESS
                            && empty.agents == 0 && empty.points == 0);
    cbs.execution = NULL;
    bts_navigation_cancellation_destroy(token);
    BtsTimedPoint detourPoints[5] = {{{-2, 0, 0}, 0, 0},
                                     {{-2, 3, 0}, 0, 1},
                                     {{2, 3, 0}, 0, 5},
                                     {{2, 0, 0}, 0, 6},
                                     {{2, 0, 0}, 0, 7}};
    BtsReservationRecoverySchedule detour = {0, 5, 24, BTS_MOVEMENT_STATE_INIT};
    detour.terminal.position = (BtsVec3){2, 0, 0};
    BtsPreparedReservation alternatives[2] = {agents[0], agents[0]};
    alternatives[0].can_wait = alternatives[1].can_wait = 0;
    alternatives[1].schedule = &detour;
    alternatives[1].points = detourPoints;
    alternatives[1].point_count = 5;
    BtsPreparedReservation other = agents[1];
    other.can_wait = 0;
    BtsPreparedReservationCatalog catalogs[2] = {{alternatives, 2, NULL}, {&other, 1, NULL}};
    uint64_t selected[2] = {UINT64_MAX, UINT64_MAX};
    BtsReservationCatalogBuffer catalog = BTS_RESERVATION_CATALOG_BUFFER_INIT;
    catalog.recovery = &output;
    catalog.selected_routes = selected;
    catalog.selected_capacity = 2;
    bts_test_accumulate(&ok,
                        bts_reservations_preview_catalog(table, catalogs, 2, &config, &catalog)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_SUCCESS && catalog.selected_count == 2
                            && selected[0] == 1 && selected[1] == 0
                            && catalog.total_arrival_seconds == 10 && catalog.expansions > 0
                            && catalog.conflict_witnesses > 0);
    bts_test_accumulate(&ok,
                        bts_navigation_reservations_info(table, &empty) == BTS_NAVIGATION_SUCCESS
                            && empty.agents == 0);
    catalog.selected_capacity = 1;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_catalog(table, catalogs, 2, &config, &catalog)
                            == BTS_NAVIGATION_BUDGET_EXCEEDED);
    catalog.selected_capacity = 2;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_catalog(table, catalogs, 2, &config, &catalog)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_SUCCESS && selected[0] == 1);
    cbs.maximum_bytes = 1;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_BUDGET_EXCEEDED);
    cbs.maximum_bytes = BTS_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_BYTES;
    config.algorithm = UINT32_MAX;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    config.algorithm = BTS_RESERVATION_ALGORITHM_CBS;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_SUCCESS && info.point_count > 6);
    BtsReservationInfo before = BTS_RESERVATION_INFO_INIT;
    bts_test_accumulate(&ok,
                        bts_navigation_reservations_info(table, &before) == BTS_NAVIGATION_SUCCESS);
    /* Validate output capacity before admission; preserve output on API refusal. */
    output.point_capacity = 0;
    info.path_status = UINT32_MAX;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_BUDGET_EXCEEDED
                            && info.path_status == UINT32_MAX);
    output.point_capacity = 128;
    schedules[0].terminal.velocity.x = 1;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_INVALID_REQUEST);
    BtsReservationInfo after = BTS_RESERVATION_INFO_INIT;
    bts_test_accumulate(&ok,
                        bts_navigation_reservations_info(table, &after) == BTS_NAVIGATION_SUCCESS
                            && before.agents == after.agents && before.points == after.points);
    /* The published 72-byte prefix has no strategy pointer and keeps priority defaults. */
    schedules[0].terminal.velocity.x = 0;
    config.struct_size = 72;
    config.algorithm = UINT32_MAX;
    config.cbs_settings = NULL;
    bts_test_accumulate(&ok,
                        bts_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == BTS_NAVIGATION_SUCCESS
                            && info.path_status == BTS_PATH_SUCCESS);
    bts_navigation_reservations_destroy(table);
    if (!ok)
        fputs("prepared forecast ABI admission failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
