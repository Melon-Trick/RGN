#include <rgn/configuration_defaults.h>
#include <rgn/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"
int main(void) {
    int ok = 1;
    RgnReservationSettings settings = RGN_RESERVATION_SETTINGS_INIT;
    settings.maximum_points = 128;
    settings.delay_step_seconds = .25;
    settings.maximum_delay_steps = 32;
    RgnReservations* table = NULL;
    rgn_test_accumulate(
        &ok, rgn_navigation_reservations_create(&settings, &table) == RGN_NAVIGATION_SUCCESS);
    uint32_t status = UINT32_MAX;
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_advance(table, 1, 0, &status)
                                == RGN_NAVIGATION_SUCCESS
                            && status == RGN_RESERVATION_SUCCESS);
    RgnMovementState observed[2] = {RGN_MOVEMENT_STATE_INIT, RGN_MOVEMENT_STATE_INIT};
    observed[0].position = (RgnVec3){-2, 0, 0};
    observed[1].position = (RgnVec3){0, -2, 0};
    RgnTimedPoint points[2][3] = {{{{-2, 0, 0}, 0, 0}, {{2, 0, 0}, 0, 4}, {{2, 0, 0}, 0, 5}},
                                  {{{0, -2, 0}, 0, 0}, {{0, 2, 0}, 0, 4}, {{0, 2, 0}, 0, 5}}};
    RgnReservationRecoverySchedule schedules[2] = {{0, 3, 16, RGN_MOVEMENT_STATE_INIT},
                                                   {0, 3, 16, RGN_MOVEMENT_STATE_INIT}};
    schedules[0].terminal.position = points[0][2].position;
    schedules[1].terminal.position = points[1][2].position;
    RgnPreparedReservation agents[2] = {
        {{1, 1, .4f, {0, 0, 0}}, &observed[0], &schedules[0], points[0], 3, 0, 0},
        {{1, 2, .4f, {0, 0, 0}}, &observed[1], &schedules[1], points[1], 3, 0, 0}};
    RgnReservationRecoverySettings config = RGN_RESERVATION_RECOVERY_SETTINGS_INIT;
    config.time_step = .25f;
    config.tracking_margin = 0;
    config.maximum_steps = 64;
    config.maximum_points = 128;
    config.maximum_agents = 2;
    config.goal_hold_seconds = 1;
    config.delay_departure = 1;
    config.maximum_priority_orders = 2;
    RgnReservationRecoverySchedule outputSchedules[2];
    RgnTimedPoint outputPoints[128];
    RgnReservationRecoveryInfo info = RGN_RESERVATION_RECOVERY_INFO_INIT;
    RgnReservationRecoveryBuffer output = RGN_RESERVATION_RECOVERY_BUFFER_INIT;
    output.schedules = outputSchedules;
    output.schedule_capacity = 2;
    output.points = outputPoints;
    output.point_capacity = 128;
    output.info = &info;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_NO_PATH);
    agents[0].can_wait = agents[1].can_wait = 1;
    /* CBS preview executes the native search but does not publish its schedules. */
    RgnReservationCbsSettings cbs = RGN_RESERVATION_CBS_SETTINGS_INIT;
    config.algorithm = RGN_RESERVATION_ALGORITHM_CBS;
    config.cbs_settings = &cbs;
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_SUCCESS && info.point_count > 6);
    RgnReservationInfo empty = RGN_RESERVATION_INFO_INIT;
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_info(table, &empty) == RGN_NAVIGATION_SUCCESS
                            && empty.agents == 0 && empty.points == 0);
    RgnCancellationToken* token = NULL;
    RgnExecutionControl execution = RGN_EXECUTION_CONTROL_INIT;
    rgn_test_accumulate(&ok, rgn_navigation_cancellation_create(&token) == RGN_NAVIGATION_SUCCESS);
    rgn_test_accumulate(&ok, rgn_navigation_cancellation_cancel(token) == RGN_NAVIGATION_SUCCESS);
    execution.cancellation = token;
    cbs.execution = &execution;
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_CANCELLED && info.point_count == 0);
    cbs.struct_size = 40; /* Published ABI1.116 prefix must ignore the appended control. */
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_SUCCESS);
    cbs.struct_size = 44; /* A partial pointer tail is never dereferenced. */
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_cbs(table, agents, 2, &config, &output)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    cbs.struct_size = sizeof(cbs);
    execution.cancellation = NULL;
    execution.maximum_seconds = 1e-300;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_TIMED_OUT && info.point_count == 0);
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_info(table, &empty) == RGN_NAVIGATION_SUCCESS
                            && empty.agents == 0 && empty.points == 0);
    cbs.execution = NULL;
    rgn_navigation_cancellation_destroy(token);
    RgnTimedPoint detourPoints[5] = {{{-2, 0, 0}, 0, 0},
                                     {{-2, 3, 0}, 0, 1},
                                     {{2, 3, 0}, 0, 5},
                                     {{2, 0, 0}, 0, 6},
                                     {{2, 0, 0}, 0, 7}};
    RgnReservationRecoverySchedule detour = {0, 5, 24, RGN_MOVEMENT_STATE_INIT};
    detour.terminal.position = (RgnVec3){2, 0, 0};
    RgnPreparedReservation alternatives[2] = {agents[0], agents[0]};
    alternatives[0].can_wait = alternatives[1].can_wait = 0;
    alternatives[1].schedule = &detour;
    alternatives[1].points = detourPoints;
    alternatives[1].point_count = 5;
    RgnPreparedReservation other = agents[1];
    other.can_wait = 0;
    RgnPreparedReservationCatalog catalogs[2] = {{alternatives, 2, NULL}, {&other, 1, NULL}};
    uint64_t selected[2] = {UINT64_MAX, UINT64_MAX};
    RgnReservationCatalogBuffer catalog = RGN_RESERVATION_CATALOG_BUFFER_INIT;
    catalog.recovery = &output;
    catalog.selected_routes = selected;
    catalog.selected_capacity = 2;
    rgn_test_accumulate(&ok,
                        rgn_reservations_preview_catalog(table, catalogs, 2, &config, &catalog)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_SUCCESS && catalog.selected_count == 2
                            && selected[0] == 1 && selected[1] == 0
                            && catalog.total_arrival_seconds == 10 && catalog.expansions > 0
                            && catalog.conflict_witnesses > 0);
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_info(table, &empty) == RGN_NAVIGATION_SUCCESS
                            && empty.agents == 0);
    catalog.selected_capacity = 1;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_catalog(table, catalogs, 2, &config, &catalog)
                            == RGN_NAVIGATION_BUDGET_EXCEEDED);
    catalog.selected_capacity = 2;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_catalog(table, catalogs, 2, &config, &catalog)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_SUCCESS && selected[0] == 1);
    cbs.maximum_bytes = 1;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_BUDGET_EXCEEDED);
    cbs.maximum_bytes = RGN_CONFIG_RUNTIME_RESERVATION_CBS_MAXIMUM_BYTES;
    config.algorithm = UINT32_MAX;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    config.algorithm = RGN_RESERVATION_ALGORITHM_CBS;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_SUCCESS && info.point_count > 6);
    RgnReservationInfo before = RGN_RESERVATION_INFO_INIT;
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_info(table, &before) == RGN_NAVIGATION_SUCCESS);
    /* Validate output capacity before admission; preserve output on API refusal. */
    output.point_capacity = 0;
    info.path_status = UINT32_MAX;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_BUDGET_EXCEEDED
                            && info.path_status == UINT32_MAX);
    output.point_capacity = 128;
    schedules[0].terminal.velocity.x = 1;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_INVALID_REQUEST);
    RgnReservationInfo after = RGN_RESERVATION_INFO_INIT;
    rgn_test_accumulate(&ok,
                        rgn_navigation_reservations_info(table, &after) == RGN_NAVIGATION_SUCCESS
                            && before.agents == after.agents && before.points == after.points);
    /* The published 72-byte prefix has no strategy pointer and keeps priority defaults. */
    schedules[0].terminal.velocity.x = 0;
    config.struct_size = 72;
    config.algorithm = UINT32_MAX;
    config.cbs_settings = NULL;
    rgn_test_accumulate(&ok,
                        rgn_reservations_publish_prepared(table, agents, 2, &config, &output)
                                == RGN_NAVIGATION_SUCCESS
                            && info.path_status == RGN_PATH_SUCCESS);
    rgn_navigation_reservations_destroy(table);
    if (!ok)
        fputs("prepared forecast ABI admission failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
