#include <rgn/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"

/* Exercise the actual C boundary: allocation failures must be statuses, not C++ exceptions. */
static int destination_admission(void) {
    RgnNavigationEngineCreateInfo settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    settings.maximum_retained_bytes = 65536;
    RgnNavigationEngine* engine = NULL;
    if (rgn_navigation_engine_create(&settings, &engine) != RGN_NAVIGATION_SUCCESS)
        return 0;
    const RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    const RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnNavigationEngineHandle agent = {0, 0};
    int ok = rgn_navigation_engine_agent_create(engine, &profile, &movement, &agent)
             == RGN_NAVIGATION_SUCCESS;
    const RgnVec3 destination = {1, 2, 3};
    RgnNavigationStatus status = RGN_NAVIGATION_SUCCESS;
    unsigned added = 0;
    if (ok) {
        for (; added < 8192; ++added) {
            status = rgn_navigation_engine_append_destination(engine, &agent, &destination);
            if (status != RGN_NAVIGATION_SUCCESS)
                break;
        }
        RgnNavigationEngineRuntimeStats stats = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
        rgn_test_accumulate(&ok,
                            added > 0 && added < 8192 && status == RGN_NAVIGATION_OUT_OF_MEMORY
                                && rgn_navigation_engine_get_runtime_stats(engine, &stats)
                                       == RGN_NAVIGATION_SUCCESS
                                && stats.retained_payload_bytes <= settings.maximum_retained_bytes);
        rgn_test_accumulate(
            &ok,
            rgn_navigation_engine_cancel(engine, &agent) == RGN_NAVIGATION_SUCCESS
                && rgn_navigation_engine_append_destination(engine, &agent, &destination)
                       == RGN_NAVIGATION_SUCCESS);
    }
    rgn_navigation_engine_destroy(engine);
    if (!ok)
        fputs("waypoint refusal must stay inside the C ABI and permit recovery\n", stderr);
    return ok;
}

static int obstacle_admission(void) {
    RgnNavigationEngineCreateInfo settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    settings.maximum_retained_bytes = 4096;
    settings.worker_count = 1;
    RgnNavigationEngine* engine = NULL;
    if (rgn_navigation_engine_create(&settings, &engine) != RGN_NAVIGATION_SUCCESS)
        return 0;
    RgnNavigationTemporaryObstacleObservation observation =
        RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT;
    observation.bounds.max = (RgnVec3){1, 1, 1};
    observation.delta_seconds = 0;
    unsigned accepted = 0;
    int refused = 0;
    int ok = 1;
    for (unsigned id = 1; id <= 1024; ++id) {
        observation.id = id;
        RgnNavigationEngineRuntimeStats before = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
        RgnNavigationEngineRuntimeStats after = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
        rgn_test_accumulate(&ok,
                            rgn_navigation_engine_get_runtime_stats(engine, &before)
                                == RGN_NAVIGATION_SUCCESS);
        RgnNavigationTemporaryObstacleState state = RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
        const RgnNavigationStatus status =
            rgn_navigation_engine_observe_temporary_obstacle(engine, &observation, &state);
        rgn_test_accumulate(
            &ok, rgn_navigation_engine_get_runtime_stats(engine, &after) == RGN_NAVIGATION_SUCCESS);
        if (status != RGN_NAVIGATION_SUCCESS) {
            refused = 1;
            rgn_test_accumulate(&ok,
                                status == RGN_NAVIGATION_OUT_OF_MEMORY
                                    && state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT
                                    && before.retained_payload_bytes == after.retained_payload_bytes
                                    && rgn_navigation_engine_remove_temporary_obstacle(engine, id)
                                           == RGN_NAVIGATION_INVALID_ARGUMENT);
            break;
        }
        ++accepted;
        rgn_test_accumulate(&ok,
                            state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING
                                && after.retained_payload_bytes > before.retained_payload_bytes
                                && after.retained_payload_bytes <= settings.maximum_retained_bytes);
    }
    rgn_test_accumulate(&ok, refused && accepted > 0);
    for (unsigned id = 1; id <= accepted; ++id)
        rgn_test_accumulate(&ok,
                            rgn_navigation_engine_remove_temporary_obstacle(engine, id)
                                == RGN_NAVIGATION_SUCCESS);
    RgnNavigationTemporaryObstacleState state = RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
    rgn_test_accumulate(
        &ok,
        rgn_navigation_engine_observe_temporary_obstacle(engine, &observation, &state)
                == RGN_NAVIGATION_SUCCESS
            && state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING);
    rgn_navigation_engine_destroy(engine);
    if (!ok)
        fputs("obstacle admission must return a C status, roll back and permit recovery\n", stderr);
    return ok;
}

/* Measure setup admission, then recreate at that exact limit. Promoting an existing
 * observation must fail at the real owner allocation boundary and preserve its timer. */
static int obstacle_owner_admission(void) {
    uint64_t setup_bytes = 0;
    for (unsigned pass = 0; pass < 2; ++pass) {
        RgnNavigationEngineCreateInfo settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
        settings.worker_count = 1;
        settings.maximum_retained_bytes = pass == 0 ? 65536 : setup_bytes;
        RgnNavigationEngine* engine = NULL;
        int ok = rgn_navigation_engine_create(&settings, &engine) == RGN_NAVIGATION_SUCCESS;
        RgnNavigationVolumeCreateInfo volume_settings = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
        volume_settings.bounds = (RgnAabb){{0, 0, 0}, {8, 8, 8}};
        volume_settings.voxel_size = 1;
        volume_settings.maximum_voxels = 1024;
        RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
        rgn_test_accumulate(
            &ok,
            rgn_navigation_engine_build_volume(engine, NULL, 0, &volume_settings, &region)
                == RGN_NAVIGATION_SUCCESS);
        RgnNavigationTemporaryObstacleObservation observation =
            RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT;
        observation.id = 1;
        observation.bounds = (RgnAabb){{2, 2, 2}, {3, 3, 3}};
        observation.delta_seconds = 0;
        RgnNavigationTemporaryObstacleState state = RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
        /* Several observation nodes leave room for the earlier region-publication peak. */
        for (uint64_t id = 1; id <= 8; ++id) {
            observation.id = id;
            rgn_test_accumulate(
                &ok,
                rgn_navigation_engine_observe_temporary_obstacle(engine, &observation, &state)
                        == RGN_NAVIGATION_SUCCESS
                    && state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING);
        }
        observation.id = 1;
        RgnNavigationEngineRuntimeStats before = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
        RgnNavigationEngineRuntimeStats after = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
        rgn_test_accumulate(&ok,
                            rgn_navigation_engine_get_runtime_stats(engine, &before)
                                == RGN_NAVIGATION_SUCCESS);
        if (pass == 0) {
            setup_bytes = before.retained_payload_bytes;
            observation.delta_seconds = 100;
            rgn_test_accumulate(
                &ok,
                rgn_navigation_engine_observe_temporary_obstacle(engine, &observation, &state)
                        == RGN_NAVIGATION_SUCCESS
                    && state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_INTEGRATED);
            rgn_test_accumulate(
                &ok,
                rgn_navigation_engine_get_runtime_stats(engine, &after) == RGN_NAVIGATION_SUCCESS
                    && after.retained_payload_bytes > before.retained_payload_bytes);
        } else {
            observation.delta_seconds = 100;
            state = RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
            rgn_test_accumulate(&ok,
                                before.retained_payload_bytes == setup_bytes
                                    && rgn_navigation_engine_observe_temporary_obstacle(
                                           engine, &observation, &state)
                                           == RGN_NAVIGATION_OUT_OF_MEMORY
                                    && state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT);
            rgn_test_accumulate(
                &ok,
                rgn_navigation_engine_get_runtime_stats(engine, &after) == RGN_NAVIGATION_SUCCESS
                    && after.retained_payload_bytes == before.retained_payload_bytes);
            observation.delta_seconds = 0;
            rgn_test_accumulate(
                &ok,
                rgn_navigation_engine_observe_temporary_obstacle(engine, &observation, &state)
                        == RGN_NAVIGATION_SUCCESS
                    && state == RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVING);
            rgn_test_accumulate(
                &ok,
                rgn_navigation_engine_remove_temporary_obstacle(engine, observation.id)
                    == RGN_NAVIGATION_SUCCESS);
        }
        rgn_navigation_engine_destroy(engine);
        if (!ok) {
            fputs("occlusion owner admission must preserve C output and observation state\n",
                  stderr);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    if (!obstacle_owner_admission())
        return EXIT_FAILURE;
    if (!obstacle_admission())
        return EXIT_FAILURE;
    if (!destination_admission())
        return EXIT_FAILURE;
    RgnNavigationVolume* volume = NULL;
    if (rgn_navigation_volume_create_empty((RgnAabb){{0, 0, 0}, {2, 2, 2}}, 0.5F, 1000, &volume)
        != RGN_NAVIGATION_SUCCESS)
        return EXIT_FAILURE;
    unsigned refused_removals = 0;
    unsigned accepted_removals = 0;
    int ok = 1;
    for (uint64_t budget = 128; budget <= 16384 && ok; budget += 32) {
        RgnNavigationEngineCreateInfo settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
        settings.maximum_retained_bytes = budget;
        RgnNavigationEngine* engine = NULL;
        RgnNavigationStatus status = rgn_navigation_engine_create(&settings, &engine);
        if (status == RGN_NAVIGATION_OUT_OF_MEMORY) {
            rgn_test_accumulate(&ok, engine == NULL);
            continue;
        }
        if (status != RGN_NAVIGATION_SUCCESS || engine == NULL) {
            ok = 0;
            break;
        }
        RgnNavigationEngineRegionInfo first = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
        unsigned count = 0;
        for (; count < 32; ++count) {
            RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
            status = rgn_navigation_engine_add_volume(engine, volume, &region);
            if (status != RGN_NAVIGATION_SUCCESS) {
                rgn_test_accumulate(&ok,
                                    status == RGN_NAVIGATION_BUDGET_EXCEEDED
                                        || status == RGN_NAVIGATION_OUT_OF_MEMORY);
                break;
            }
            if (count == 0)
                first = region;
        }
        if (count != 0) {
            /* Competing agent tables consume slack left by a refused region batch. This keeps
             * removal pressure real when registry growth needs more scratch than removal. */
            const RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
            const RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
            for (unsigned index = 0; index < 128; ++index) {
                RgnNavigationEngineHandle agent = {0, 0};
                status = rgn_navigation_engine_agent_create(engine, &profile, &movement, &agent);
                if (status != RGN_NAVIGATION_SUCCESS) {
                    rgn_test_accumulate(&ok,
                                        status == RGN_NAVIGATION_BUDGET_EXCEEDED
                                            || status == RGN_NAVIGATION_OUT_OF_MEMORY);
                    break;
                }
            }
            RgnNavigationEngineRuntimeStats before = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
            RgnNavigationEngineRuntimeStats after = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
            rgn_test_accumulate(&ok,
                                rgn_navigation_engine_get_runtime_stats(engine, &before)
                                    == RGN_NAVIGATION_SUCCESS);
            status = rgn_navigation_engine_remove_region(engine, &first.handle);
            if (status == RGN_NAVIGATION_OUT_OF_MEMORY) {
                ++refused_removals;
                rgn_test_accumulate(&ok,
                                    rgn_navigation_engine_get_runtime_stats(engine, &after)
                                            == RGN_NAVIGATION_SUCCESS
                                        && before.retained_payload_bytes
                                               == after.retained_payload_bytes);
                /* The refused transaction must not retire the region handle. */
                rgn_test_accumulate(&ok,
                                    rgn_navigation_engine_remove_region(engine, &first.handle)
                                        == RGN_NAVIGATION_OUT_OF_MEMORY);
            } else {
                ++accepted_removals;
                rgn_test_accumulate(
                    &ok,
                    status == RGN_NAVIGATION_SUCCESS
                        && rgn_navigation_engine_remove_region(engine, &first.handle)
                               == RGN_NAVIGATION_INVALID_ARGUMENT);
            }
            if (!ok)
                printf("budget=%llu regions=%u status=%d before=%llu after=%llu\n",
                       (unsigned long long)budget,
                       count,
                       status,
                       (unsigned long long)before.retained_payload_bytes,
                       (unsigned long long)after.retained_payload_bytes);
        }
        rgn_navigation_engine_destroy(engine);
    }
    rgn_navigation_volume_destroy(volume);
    printf(
        "C removal budget sweep: %u refused, %u accepted\n", refused_removals, accepted_removals);
    if (!ok || refused_removals == 0 || accepted_removals == 0) {
        fputs("engine removal memory-boundary contract failed\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
