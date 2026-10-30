#include <rgn/native_api.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_check.h"

int main(void) {
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    RgnNativeVersionInfo version = RGN_NATIVE_VERSION_INFO_INIT;
    RgnNavigationEngineCreateInfo settings = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine = NULL;
    if (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) != RGN_NAVIGATION_SUCCESS
        || !api.engine_build_ground_lod
        || rgn_native_get_version(&version) != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_engine_create(&settings, &engine) != RGN_NAVIGATION_SUCCESS)
        return EXIT_FAILURE;
    const RgnTriangle triangles[2] = {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}},
                                      {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}};
    const RgnAabb bounds = {{0, 0, -1}, {32, 32, 3}};
    RgnGroundNavigationSettings ground[2] = {RGN_GROUND_NAVIGATION_SETTINGS_INIT,
                                             RGN_GROUND_NAVIGATION_SETTINGS_INIT};
    RgnGroundStreamingSettings streaming[2] = {RGN_GROUND_STREAMING_SETTINGS_INIT,
                                               RGN_GROUND_STREAMING_SETTINGS_INIT};
    RgnNavigationEngineRegionInfo regions[2] = {RGN_NAVIGATION_ENGINE_REGION_INFO_INIT,
                                                RGN_NAVIGATION_ENGINE_REGION_INFO_INIT};
    RgnGroundStreamingUpdate updates[2] = {RGN_GROUND_STREAMING_UPDATE_INIT,
                                           RGN_GROUND_STREAMING_UPDATE_INIT};
    RgnGroundLodLevelRequest requests[2] = {RGN_GROUND_LOD_LEVEL_REQUEST_INIT,
                                            RGN_GROUND_LOD_LEVEL_REQUEST_INIT};
    const RgnGroundLodLevelRequest* levels[2] = {&requests[0], &requests[1]};
    RgnGroundLodResultInfo info = RGN_GROUND_LOD_RESULT_INFO_INIT;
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
    /* Both public encodings disable detail samples while retaining the polygon hull. */
    ground[0].detail_sample_distance = 0;
    ground[1].detail_sample_distance = .5F;
    ground[1].maximum_vertices_per_polygon = 3;
    RgnNavigationStatus status =
        api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info);
    if ((version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_GROUND_STREAMING)
        == 0) {
        rgn_navigation_engine_destroy(engine);
        return status == RGN_NAVIGATION_NOT_SUPPORTED && regions[0].handle.generation == 0
                       && regions[1].handle.generation == 0
                   ? EXIT_SUCCESS
                   : EXIT_FAILURE;
    }
    int ok = status == RGN_NAVIGATION_SUCCESS && info.stage == RGN_GROUND_LOD_COMPLETE
             && info.failed_level == UINT64_MAX && info.attempted_level_count == 2
             && info.input_triangle_count == 2;
    RgnGroundNavigationInfo first = RGN_GROUND_NAVIGATION_INFO_INIT;
    RgnGroundNavigationInfo second = RGN_GROUND_NAVIGATION_INFO_INIT;
    rgn_test_accumulate(
        &ok,
        rgn_navigation_engine_get_ground_info(engine, &regions[0].handle, &first)
                == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_engine_get_ground_info(engine, &regions[1].handle, &second)
                   == RGN_NAVIGATION_SUCCESS
            && second.polygon_count > first.polygon_count);
    const RgnNavigationEngineHandle saved[2] = {regions[0].handle, regions[1].handle};
    RgnNavigationEngineRuntimeStats before = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    RgnNavigationEngineRuntimeStats after = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    rgn_test_accumulate(
        &ok, rgn_navigation_engine_get_runtime_stats(engine, &before) == RGN_NAVIGATION_SUCCESS);
    streaming[1].tile_size = 16; /* Four required tiles, but this level permits only one. */
    status = api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info);
    rgn_test_accumulate(
        &ok,
        status == RGN_NAVIGATION_BUDGET_EXCEEDED && info.stage == RGN_GROUND_LOD_BUILD
            && info.failed_level == 1 && info.attempted_level_count == 2
            && regions[0].handle.generation == 0 && regions[1].handle.generation == 0
            && updates[0].active_tile_count == 1
            && rgn_navigation_engine_get_runtime_stats(engine, &after) == RGN_NAVIGATION_SUCCESS
            && after.retained_payload_bytes == before.retained_payload_bytes);
    RgnGroundStreamingState state = RGN_GROUND_STREAMING_STATE_INIT;
    for (size_t i = 0; i < 2; ++i)
        rgn_test_accumulate(&ok,
                            api.engine_get_ground_stream_state(engine, &saved[i], &state)
                                == RGN_NAVIGATION_SUCCESS);
    streaming[1].maximum_input_triangles = 1;
    rgn_test_accumulate(&ok,
                        api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info)
                                == RGN_NAVIGATION_BUDGET_EXCEEDED
                            && info.stage == RGN_GROUND_LOD_CAPTURE
                            && info.failed_level == UINT64_MAX && info.attempted_level_count == 0
                            && info.input_triangle_count == 2);
    ground[1].cell_size = 0;
    rgn_test_accumulate(&ok,
                        api.engine_build_ground_lod(engine, triangles, 2, &bounds, levels, 2, &info)
                                == RGN_NAVIGATION_INVALID_ARGUMENT
                            && info.stage == RGN_GROUND_LOD_VALIDATION && info.failed_level == 1);
    for (size_t i = 0; i < 2; ++i)
        rgn_test_accumulate(
            &ok, rgn_navigation_engine_remove_region(engine, &saved[i]) == RGN_NAVIGATION_SUCCESS);
    rgn_navigation_engine_destroy(engine);
    if (!ok)
        fputs("atomic Ground LOD C transport failed\n", stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
