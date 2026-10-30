#include <rgn/configuration_defaults.h>
#include <rgn/native_api.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "c_api_cbs_search_contracts.h"
#include "c_api_test_check.h"
static void closed_contacts(int* ok) {
    RgnReservationSettings settings = RGN_RESERVATION_SETTINGS_INIT;
    RgnReservations* table = NULL;
    if (rgn_navigation_reservations_create(&settings, &table) != RGN_NAVIGATION_SUCCESS) {
        *ok = 0;
        return;
    }
    const float radii[] = {.3f, 1.e-8f, 1.e-15f};
    const double dt = (double)(1.f / 60.f);
    uint64_t generation = 0;
    for (unsigned r = 0; r < 3; ++r)
        for (unsigned split = 0; split < 2; ++split) {
            const float radius = radii[r];
            uint32_t status = UINT32_MAX;
            ++generation;
            rgn_test_accumulate(ok,
                                rgn_navigation_reservations_advance(table, generation, 0, &status)
                                        == RGN_NAVIGATION_SUCCESS
                                    && status == RGN_RESERVATION_SUCCESS);
            const RgnTimedPoint raw[] = {
                {{-7, 0, 0}, 0, 0}, {{0, 0, 0}, 0, dt}, {{7, 0, 0}, 0, 2 * dt}};
            const RgnTimedPoint compact[] = {raw[0], raw[2]};
            RgnReservationConflict conflict = RGN_RESERVATION_CONFLICT_INIT;
            rgn_test_accumulate(ok,
                                rgn_navigation_reservations_reserve(table,
                                                                    generation,
                                                                    1,
                                                                    radius / 2,
                                                                    split ? raw : compact,
                                                                    split ? 3 : 2,
                                                                    &conflict)
                                        == RGN_NAVIGATION_SUCCESS
                                    && conflict.status == RGN_RESERVATION_SUCCESS);
            const float gaps[] = {nextafterf(radius, 0), radius, nextafterf(radius, INFINITY)};
            for (unsigned g = 0; g < 3; ++g) {
                const RgnTimedPoint hold[] = {{{0x1.5fa9a6p+1f, gaps[g], 0}, 0, 0},
                                              {{0x1.5fa9a6p+1f, gaps[g], 0}, 0, 2 * dt}};
                const uint32_t expected =
                    g < 2 ? RGN_RESERVATION_CONFLICT : RGN_RESERVATION_SUCCESS;
                rgn_test_accumulate(ok,
                                    rgn_navigation_reservations_check(
                                        table, generation, 2, radius / 2, hold, 2, &conflict)
                                            == RGN_NAVIGATION_SUCCESS
                                        && conflict.status == expected);
            }
        }
    rgn_navigation_reservations_destroy(table);
}
static void mixed_radius_contacts(int* ok) {
    RgnReservationSettings settings = RGN_RESERVATION_SETTINGS_INIT;
    RgnReservations* table = NULL;
    if (rgn_navigation_reservations_create(&settings, &table) != RGN_NAVIGATION_SUCCESS) {
        *ok = 0;
        return;
    }
    const float scales[] = {.5f, 1.f, 8.f};
    const int powers[] = {30, 60, 100};
    uint64_t generation = 0;
    for (unsigned scale = 0; scale < 3; ++scale)
        for (unsigned power = 0; power < 3; ++power)
            for (unsigned axis = 0; axis < 3; ++axis)
                for (int direction = -1; direction <= 1; direction += 2)
                    for (unsigned reverse = 0; reverse < 2; ++reverse)
                        for (int factor = 0; factor < 3; ++factor) {
                            const float large = scales[scale], tiny = ldexpf(large, -powers[power]);
                            float a[3] = {0}, b[3] = {0};
                            a[axis] = (float)direction * large;
                            b[axis] = -(float)(direction * factor) * tiny;
                            const RgnTimedPoint first[] = {{{a[0], a[1], a[2]}, 0, 0},
                                                           {{a[0], a[1], a[2]}, 0, 1}};
                            const RgnTimedPoint second[] = {{{b[0], b[1], b[2]}, 0, 0},
                                                            {{b[0], b[1], b[2]}, 0, 1}};
                            uint32_t status = UINT32_MAX;
                            ++generation;
                            rgn_test_accumulate(
                                ok,
                                rgn_navigation_reservations_advance(table, generation, 0, &status)
                                        == RGN_NAVIGATION_SUCCESS
                                    && status == RGN_RESERVATION_SUCCESS);
                            RgnReservationConflict conflict = RGN_RESERVATION_CONFLICT_INIT;
                            rgn_test_accumulate(
                                ok,
                                rgn_navigation_reservations_reserve(table,
                                                                    generation,
                                                                    1,
                                                                    reverse ? tiny : large,
                                                                    reverse ? second : first,
                                                                    2,
                                                                    &conflict)
                                        == RGN_NAVIGATION_SUCCESS
                                    && conflict.status == RGN_RESERVATION_SUCCESS);
                            const uint32_t expected =
                                factor < 2 ? RGN_RESERVATION_CONFLICT : RGN_RESERVATION_SUCCESS;
                            rgn_test_accumulate(
                                ok,
                                rgn_navigation_reservations_check(table,
                                                                  generation,
                                                                  2,
                                                                  reverse ? large : tiny,
                                                                  reverse ? first : second,
                                                                  2,
                                                                  &conflict)
                                        == RGN_NAVIGATION_SUCCESS
                                    && conflict.status == expected);
                        }
    rgn_navigation_reservations_destroy(table);
}
int main(void) {
    int ok = 1;
    closed_contacts(&ok);
    mixed_radius_contacts(&ok);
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
    rgn_test_accumulate(&ok, verifyCbsExecution(table, agents, &config, &output, &cbs));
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
    /* ABI 1.139 appends one indivisible output group. Legacy and partially present
       tails must remain untouched; a future descriptor may retain unknown bytes. */
    const size_t prefix = offsetof(RgnReservationCatalogBuffer, prepared_agents);
    const size_t sizes[] = {prefix,
                            prefix + 8,
                            prefix + 16,
                            prefix + 20,
                            sizeof(RgnReservationCatalogBuffer),
                            sizeof(RgnReservationCatalogBuffer) + 8};
    for (size_t index = 0; index < sizeof(sizes) / sizeof(sizes[0]); ++index) {
        struct {
            RgnReservationCatalogBuffer value;
            unsigned char future[16];
        } guarded;
        // One complete local object, including its future tail; sentinel bytes test untouched ABI
        // output.
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memset(&guarded, 0xA5, sizeof(guarded));
        // The shared-type ABI prefix is within both live descriptors; future sentinel bytes stay
        // intact.
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memcpy(&guarded.value, &catalog, prefix);
        guarded.value.struct_size = (uint32_t)sizes[index];
        rgn_test_accumulate(
            &ok,
            rgn_reservations_preview_catalog(table, catalogs, 2, &config, &guarded.value)
                    == RGN_NAVIGATION_SUCCESS
                && info.path_status == RGN_PATH_SUCCESS && guarded.value.selected_count == 2);
        const unsigned char* bytes = (const unsigned char*)&guarded;
        const size_t changed = sizes[index] >= sizeof(RgnReservationCatalogBuffer)
                                   ? sizeof(RgnReservationCatalogBuffer)
                                   : prefix;
        for (size_t byte = prefix; byte < sizeof(guarded); ++byte)
            rgn_test_accumulate(&ok, bytes[byte] == (byte < changed ? 0 : 0xA5));
    }
    rgn_test_accumulate(&ok, verifyBoundedCbsCatalog(table, catalogs, &config, &catalog, &cbs));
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
