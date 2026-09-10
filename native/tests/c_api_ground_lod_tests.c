#include <beyond_the_stars/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"

int main(void) {
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    BtsNavigationEngineCreateInfo settings = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine = NULL;
    if (bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) != BTS_NAVIGATION_SUCCESS
        || !api.engine_build_ground_lod
        || bts_native_get_version(&version) != BTS_NAVIGATION_SUCCESS
        || bts_navigation_engine_create(&settings, &engine) != BTS_NAVIGATION_SUCCESS)
        return EXIT_FAILURE;
    const BtsTriangle triangles[2] = {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}},
                                      {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}};
    const BtsAabb bounds = {{0, 0, -1}, {32, 32, 3}};
    BtsGroundNavigationSettings ground[2] = {BTS_GROUND_NAVIGATION_SETTINGS_INIT,
                                             BTS_GROUND_NAVIGATION_SETTINGS_INIT};
    BtsGroundStreamingSettings streaming[2] = {BTS_GROUND_STREAMING_SETTINGS_INIT,
                                               BTS_GROUND_STREAMING_SETTINGS_INIT};
    BtsNavigationEngineRegionInfo regions[2] = {BTS_NAVIGATION_ENGINE_REGION_INFO_INIT,
                                                BTS_NAVIGATION_ENGINE_REGION_INFO_INIT};
    BtsGroundStreamingUpdate updates[2] = {BTS_GROUND_STREAMING_UPDATE_INIT,
                                           BTS_GROUND_STREAMING_UPDATE_INIT};
    BtsGroundLodLevelRequest requests[2] = {BTS_GROUND_LOD_LEVEL_REQUEST_INIT,
                                            BTS_GROUND_LOD_LEVEL_REQUEST_INIT};
    const BtsGroundLodLevelRequest* levels[2] = {&requests[0], &requests[1]};
    BtsGroundLodResultInfo info = BTS_GROUND_LOD_RESULT_INFO_INIT;
    for (size_t i = 0; i < 2; ++i) {
        ground[i].maximum_generated_links = 0;
        streaming[i].tile_size = 32;
        streaming[i].tile_border = 0;
        streaming[i].coarse_cell_scale = 1;
        streaming[i].maximum_tiles = 1;
        streaming[i].asynchronous_refinement = 0;
        requests[i].ground = &ground[i];
        requests[i].streaming = &streaming[i];
        requests[i].output_region = &regions[i];
        requests[i].output_update = &updates[i];
    }
    ground[1].maximum_vertices_per_polygon = 3;
    BtsNavigationStatus status =
        api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info);
    if ((version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_GROUND_STREAMING)
        == 0) {
        bts_navigation_engine_destroy(engine);
        return status == BTS_NAVIGATION_NOT_SUPPORTED && regions[0].handle.generation == 0
                       && regions[1].handle.generation == 0
                   ? EXIT_SUCCESS
                   : EXIT_FAILURE;
    }
    int ok = status == BTS_NAVIGATION_SUCCESS && info.stage == BTS_GROUND_LOD_COMPLETE
             && info.failed_level == UINT64_MAX && info.attempted_level_count == 2
             && info.input_triangle_count == 2;
    BtsGroundNavigationInfo first = BTS_GROUND_NAVIGATION_INFO_INIT;
    BtsGroundNavigationInfo second = BTS_GROUND_NAVIGATION_INFO_INIT;
    bts_test_accumulate(
        &ok,
        bts_navigation_engine_get_ground_info(engine, &regions[0].handle, &first)
                == BTS_NAVIGATION_SUCCESS
            && bts_navigation_engine_get_ground_info(engine, &regions[1].handle, &second)
                   == BTS_NAVIGATION_SUCCESS
            && second.polygon_count > first.polygon_count);
    const BtsNavigationEngineHandle saved[2] = {regions[0].handle, regions[1].handle};
    BtsNavigationEngineRuntimeStats before = BTS_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    BtsNavigationEngineRuntimeStats after = BTS_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    bts_test_accumulate(
        &ok, bts_navigation_engine_get_runtime_stats(engine, &before) == BTS_NAVIGATION_SUCCESS);
    streaming[1].tile_size = 16; /* Four required tiles, but this level permits only one. */
    status = api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info);
    bts_test_accumulate(
        &ok,
        status == BTS_NAVIGATION_BUDGET_EXCEEDED && info.stage == BTS_GROUND_LOD_BUILD
            && info.failed_level == 1 && info.attempted_level_count == 2
            && regions[0].handle.generation == 0 && regions[1].handle.generation == 0
            && updates[0].active_tile_count == 1
            && bts_navigation_engine_get_runtime_stats(engine, &after) == BTS_NAVIGATION_SUCCESS
            && after.retained_payload_bytes == before.retained_payload_bytes);
    BtsGroundStreamingState state = BTS_GROUND_STREAMING_STATE_INIT;
    for (size_t i = 0; i < 2; ++i)
        bts_test_accumulate(&ok,
                            api.engine_get_ground_stream_state(engine, &saved[i], &state)
                                == BTS_NAVIGATION_SUCCESS);
    streaming[1].maximum_input_triangles = 1;
    bts_test_accumulate(&ok,
                        api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info)
                                == BTS_NAVIGATION_BUDGET_EXCEEDED
                            && info.stage == BTS_GROUND_LOD_CAPTURE
                            && info.failed_level == UINT64_MAX && info.attempted_level_count == 0
                            && info.input_triangle_count == 2);
    ground[1].cell_size = 0;
    bts_test_accumulate(&ok,
                        api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info)
                                == BTS_NAVIGATION_INVALID_ARGUMENT
                            && info.stage == BTS_GROUND_LOD_VALIDATION && info.failed_level == 1);
    for (size_t i = 0; i < 2; ++i)
        bts_test_accumulate(
            &ok, bts_navigation_engine_remove_region(engine, &saved[i]) == BTS_NAVIGATION_SUCCESS);
    bts_navigation_engine_destroy(engine);
    if (!ok)
        fputs("atomic Ground LOD C transport failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
