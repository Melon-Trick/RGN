#include <beyond_the_stars/native_api.h>

#include <stddef.h> // IWYU pragma: keep
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_buffer.h"
#include "c_api_test_check.h"

typedef struct ExtendedVersionInfo {
    BtsNativeVersionInfo base;
    uint64_t future_field;
} ExtendedVersionInfo;

static int test_version_and_dispatch(void) {
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    if (bts_native_api_version() != BTS_NATIVE_ABI_VERSION_MAJOR
        || bts_native_get_version(&version) != BTS_NAVIGATION_SUCCESS
        || version.api_major != BTS_NATIVE_ABI_VERSION_MAJOR
        || version.api_minor != BTS_NATIVE_ABI_VERSION_MINOR
        || version.product_major != BTS_PRODUCT_VERSION_MAJOR
        || version.product_minor != BTS_PRODUCT_VERSION_MINOR
        || (version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_ASYNC_QUERIES)
               == 0
        || (version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_MOVEMENT) == 0)
        return 1;

    ExtendedVersionInfo extended = {BTS_NATIVE_VERSION_INFO_INIT, UINT64_C(0)};
    extended.base.struct_size = (uint32_t)sizeof(extended);
    if (bts_native_get_version(&extended.base) != BTS_NAVIGATION_SUCCESS)
        return 2;

    BtsNativeVersionInfo invalid = BTS_NATIVE_VERSION_INFO_INIT;
    invalid.struct_size = sizeof(uint32_t);
    if (bts_native_get_version(&invalid) != BTS_NAVIGATION_INVALID_ARGUMENT)
        return 3;
    BtsErrorInfo error = BTS_ERROR_INFO_INIT;
    if (bts_native_get_last_error(&error) != BTS_NAVIGATION_SUCCESS
        || error.status != BTS_NAVIGATION_INVALID_ARGUMENT || error.message[0] == '\0')
        return 4;

    BtsNativeApi api = BTS_NATIVE_API_INIT;
    if (bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) != BTS_NAVIGATION_SUCCESS
        || api.abi_major != BTS_NATIVE_ABI_VERSION_MAJOR
        || api.volume_create == NULL // NOLINT(misc-include-cleaner): C NULL macro.
        || api.path_get_count == NULL || api.scheduler_submit == NULL || api.movement_update == NULL
        || api.engine_create == NULL || api.engine_build_volume == NULL
        || api.engine_connect_regions == NULL || api.movement_get_progress == NULL
        || api.engine_navigate_async == NULL || api.engine_navigate_through == NULL
        || api.engine_get_runtime_stats == NULL || api.motion_plan_get_diagnostics == NULL
        || api.motion_plan_get_segment_count == NULL || api.motion_plan_get_segment == NULL
        || api.motion_plan_get_departure == NULL
        || api.motion_plan_get_departure_guide_point == NULL
        || api.engine_get_ground_stream_state == NULL
        || (version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_ENGINE) == 0)
        return 5;
    if (bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR + 1U, &api)
        != BTS_NAVIGATION_INCOMPATIBLE_ABI)
        return 6;
    return 0;
}

static uint64_t stable_identifier(const char* name) {
    uint64_t value = UINT64_C(14695981039346656037);
    while (*name != '\0') {
        value ^= (unsigned char)*name;
        value *= UINT64_C(1099511628211);
        ++name;
    }
    return value == 0 ? 1 : value;
}

static int test_motion_segments(const BtsMotionPlan* plan) {
    uint64_t count = 0;
    BtsMotionPlan* leaf = NULL;
    BtsMotionPlanSegmentInfo segment = BTS_MOTION_PLAN_SEGMENT_INFO_INIT;
    BtsMotionPlanActionInfo action = BTS_MOTION_PLAN_ACTION_INFO_INIT;
    BtsVec3 point = {0};
    int ok =
        bts_motion_plan_get_segment_count(plan, &count) == BTS_NAVIGATION_SUCCESS && count == 1;
    bts_test_accumulate(
        &ok, bts_motion_plan_get_segment_count(NULL, &count) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_segment_count(plan, NULL) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_segment(plan, 0, &segment, &leaf)
                                == BTS_NAVIGATION_SUCCESS
                            && leaf != NULL && segment.provider != 0 && segment.has_departure == 0);
    bts_motion_plan_destroy(leaf);
    leaf = NULL;
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_segment(plan, UINT64_MAX, &segment, &leaf)
                                == BTS_NAVIGATION_INVALID_ARGUMENT
                            && leaf == NULL);
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_segment(NULL, 0, &segment, &leaf)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_segment(plan, 0, NULL, &leaf) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_segment(plan, 0, &segment, NULL)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_departure(plan, 0, &action) == BTS_NAVIGATION_NOT_READY);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_departure(plan, 1, &action) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_departure(NULL, 0, &action) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_departure(plan, 0, NULL) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_departure_guide_point(plan, 0, 0, &point)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    segment.struct_size = sizeof(uint32_t);
    action.struct_size = sizeof(uint32_t);
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_segment(plan, 0, &segment, &leaf)
                            == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_departure(plan, 0, &action) == BTS_NAVIGATION_INVALID_ARGUMENT);
    return ok;
}

static int test_motion_diagnostics(BtsNavigationEngine* engine,
                                   const BtsNavigationEngineHandle* agent) {
    BtsMotionPlan* plan = NULL;
    if (bts_navigation_engine_get_motion_plan(engine, agent, &plan) != BTS_NAVIGATION_SUCCESS)
        return 0;
    BtsMotionPlanDiagnostics info = BTS_MOTION_PLAN_DIAGNOSTICS_INIT;
    info.has_constraint_stamp = 1;
    info.constraint_domain = UINT64_MAX;
    info.constraint_source = UINT64_MAX;
    info.constraint_revision = UINT64_MAX;
    int ok = test_motion_segments(plan)
             && bts_motion_plan_get_diagnostics(plan, &info) == BTS_NAVIGATION_SUCCESS
             && info.fitting_status == BTS_TRAJECTORY_FITTING_SUCCESS
             && info.has_constraint_stamp == 1
             && info.constraint_domain == stable_identifier("beyond-the-stars.volume")
             && info.constraint_source != 0 && info.constraint_source != UINT64_MAX
             && info.constraint_revision != UINT64_MAX;
    uint32_t status = BTS_MOTION_PLAN_INVALID;
    BtsNavigationTrajectoryInfo trajectory = BTS_NAVIGATION_TRAJECTORY_INFO_INIT;
    bts_test_accumulate(
        &ok,
        bts_motion_plan_get_info(plan, &status, &trajectory) == BTS_NAVIGATION_SUCCESS
            && status == BTS_MOTION_PLAN_CERTIFIED_PROVIDER && trajectory.sample_count > 1);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_diagnostics(NULL, &info) == BTS_NAVIGATION_INVALID_ARGUMENT);
    bts_test_accumulate(
        &ok, bts_motion_plan_get_diagnostics(plan, NULL) == BTS_NAVIGATION_INVALID_ARGUMENT);
    info.struct_version = UINT32_MAX;
    bts_test_accumulate(
        &ok, bts_motion_plan_get_diagnostics(plan, &info) == BTS_NAVIGATION_INVALID_ARGUMENT);
    // A real short allocation verifies rejection before touching absent output fields.
    const size_t prefix_size = offsetof(BtsMotionPlanDiagnostics, fitting_status);
    BtsMotionPlanDiagnostics prefix_source = BTS_MOTION_PLAN_DIAGNOSTICS_INIT;
    prefix_source.struct_size = (uint32_t)prefix_size;
    BtsMotionPlanDiagnostics* short_info =
        bts_test_copy_prefix(&prefix_source, sizeof(prefix_source), prefix_size);
    if (short_info) {
        bts_test_accumulate(&ok,
                            bts_motion_plan_get_diagnostics(plan, short_info)
                                == BTS_NAVIGATION_INVALID_ARGUMENT);
        free(short_info);
    } else {
        ok = 0;
    }
    struct ExtendedDiagnostics {
        BtsMotionPlanDiagnostics base;
        uint64_t sentinel;
    } extended = {BTS_MOTION_PLAN_DIAGNOSTICS_INIT, UINT64_MAX};
    extended.base.struct_size = sizeof(extended);
    bts_test_accumulate(&ok,
                        bts_motion_plan_get_diagnostics(plan, &extended.base)
                                == BTS_NAVIGATION_SUCCESS
                            && extended.sentinel == UINT64_MAX);
    bts_motion_plan_destroy(plan);
    return ok;
}

static int test_navigation_engine(void) {
    const BtsAabb bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    BtsNavigationVolumeCreateInfo volume_info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    volume_info.bounds = bounds;
    volume_info.voxel_size = 1.0F;
    volume_info.maximum_voxels = 64;
    BtsNavigationVolume* volume = NULL;
    if (bts_navigation_volume_create(&volume_info, &volume) != BTS_NAVIGATION_SUCCESS)
        return 40;

    BtsNavigationEngineCreateInfo engine_info = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine = NULL;
    if (bts_navigation_engine_create(&engine_info, &engine) != BTS_NAVIGATION_SUCCESS
        || engine == NULL) {
        bts_navigation_volume_destroy(volume);
        return 41;
    }

    BtsNavigationEngineRegionInfo region = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
    if (bts_navigation_engine_add_volume(engine, volume, &region) != BTS_NAVIGATION_SUCCESS
        || region.handle.generation == 0) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 42;
    }

    BtsNavigationEngineRegionInfo built_region = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
    if (bts_navigation_engine_build_volume(engine, NULL, 0, &volume_info, &built_region)
            != BTS_NAVIGATION_SUCCESS
        || built_region.handle.generation == 0) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 49;
    }

    BtsNavigationConnection connection = BTS_NAVIGATION_CONNECTION_INIT;
    connection.from_region = region.handle;
    connection.to_region = built_region.handle;
    connection.entry = (BtsVec3){0.5F, 0.5F, 0.5F};
    connection.exit = (BtsVec3){0.5F, 0.5F, 0.5F};
    connection.action = stable_identifier("test.transition");
    uint64_t link = 0;
    if (bts_navigation_engine_connect_regions(engine, &connection, &link) != BTS_NAVIGATION_SUCCESS
        || link == 0) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 50;
    }

    const uint64_t volume_domain = stable_identifier("beyond-the-stars.volume");
    BtsNavigationAgentProfile profile = BTS_NAVIGATION_AGENT_PROFILE_INIT;
    profile.domains = &volume_domain;
    profile.domain_count = 1;
    BtsMovementControllerSettings movement_info = BTS_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    BtsNavigationEngineHandle agent = BTS_NAVIGATION_ENGINE_HANDLE_INVALID;
    if (bts_navigation_engine_agent_create(engine, &profile, &movement_info, &agent)
            != BTS_NAVIGATION_SUCCESS
        || agent.generation == 0) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 43;
    }

    const BtsVec3 start = {0.5F, 0.5F, 0.5F};
    const BtsVec3 goal = {3.5F, 3.5F, 3.5F};
    BtsNavigationPathQuery configured_query = BTS_NAVIGATION_PATH_QUERY_INIT;
    configured_query.start = start;
    configured_query.goal = goal;
    configured_query.preferred_clearance = 0.25F;
    configured_query.clearance_weight = 1.0F;
    configured_query.smoothing_subdivisions = 2;
    BtsNavigationEngineStartInfo started = BTS_NAVIGATION_ENGINE_START_INFO_INIT;
    if (bts_navigation_engine_navigate_query(engine, &agent, &configured_query, &started)
            != BTS_NAVIGATION_SUCCESS
        || started.request_id == 0) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 44;
    }

    if (!test_motion_diagnostics(engine, &agent)) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 51;
    }
    BtsNavigationPath* route = NULL;
    BtsNavigationEngineFrame frame = BTS_NAVIGATION_ENGINE_FRAME_INIT;
    if (bts_navigation_engine_get_route(engine, &agent, &route) != BTS_NAVIGATION_SUCCESS
        || route == NULL
        || bts_navigation_engine_get_status(engine, &agent, &frame) != BTS_NAVIGATION_SUCCESS
        || frame.request_id != started.request_id) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 45;
    }

    BtsMovementState movement = BTS_MOVEMENT_STATE_INIT;
    movement.position = start;
    movement.support = UINT32_C(257);
    if (bts_navigation_engine_update(engine, &agent, &movement, 0.1F, &frame)
        != BTS_NAVIGATION_INVALID_ARGUMENT)
        return 146;
    movement.struct_size = (uint32_t)offsetof(BtsMovementState, support);
    BtsMovementState* old_state =
        bts_test_copy_prefix(&movement, sizeof(movement), movement.struct_size);
    if (!old_state)
        return 147;
    const BtsNavigationStatus old_status =
        bts_navigation_engine_update(engine, &agent, old_state, 0.1F, &frame);
    free(old_state);
    if (old_status != BTS_NAVIGATION_SUCCESS || frame.movement.valid == 0
        || frame.progress.status != BTS_NAVIGATION_PROGRESSING) {
        bts_navigation_path_destroy(route);
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 46;
    }

    bts_navigation_path_destroy(route);
    const BtsVec3 async_goal = {2.5F, 2.5F, 2.5F};
    BtsNavigationEngineRequest* async_request = NULL;
    BtsNavigationEngineStartInfo async_result = BTS_NAVIGATION_ENGINE_START_INFO_INIT;
    if (bts_navigation_engine_navigate_async(engine, &agent, &start, &async_goal, &async_request)
            != BTS_NAVIGATION_SUCCESS
        || async_request == NULL || bts_navigation_engine_request_id(async_request) == 0
        || bts_navigation_engine_request_wait(async_request, UINT64_C(2000))
               != BTS_NAVIGATION_SUCCESS
        || bts_navigation_engine_request_get_result(async_request, &async_result)
               != BTS_NAVIGATION_SUCCESS
        || async_result.request_id == 0) {
        bts_navigation_engine_request_destroy(async_request);
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 51;
    }
    bts_navigation_engine_request_destroy(async_request);

    const BtsVec3 waypoints[] = {{1.5F, 1.5F, 1.5F}, {2.5F, 2.5F, 2.5F}};
    BtsNavigationEngineStartInfo waypoint_start = BTS_NAVIGATION_ENGINE_START_INFO_INIT;
    const BtsVec3 appended = {3.5F, 2.5F, 2.5F};
    if (bts_navigation_engine_navigate_through(
            engine, &agent, &start, waypoints, 2, &waypoint_start)
            != BTS_NAVIGATION_SUCCESS
        || bts_navigation_engine_append_destination(engine, &agent, &appended)
               != BTS_NAVIGATION_SUCCESS
        || bts_navigation_engine_notify_changed(engine, &bounds) != BTS_NAVIGATION_SUCCESS) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 52;
    }

    BtsNavigationTemporaryObstacleObservation obstacle =
        BTS_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT;
    obstacle.id = 1;
    obstacle.bounds = (BtsAabb){{1.0F, 1.0F, 1.0F}, {2.0F, 2.0F, 2.0F}};
    obstacle.delta_seconds = engine_info.stationary_obstacle_seconds;
    BtsNavigationTemporaryObstacleState obstacle_state = BTS_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
    BtsNavigationEngineRuntimeStats runtime_stats = BTS_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    if (bts_navigation_engine_observe_temporary_obstacle(engine, &obstacle, &obstacle_state)
            != BTS_NAVIGATION_SUCCESS
        || obstacle_state != BTS_NAVIGATION_TEMPORARY_OBSTACLE_INTEGRATED
        || bts_navigation_engine_get_runtime_stats(engine, &runtime_stats) != BTS_NAVIGATION_SUCCESS
        || runtime_stats.local_invalidations == 0
        || bts_navigation_engine_remove_temporary_obstacle(engine, obstacle.id)
               != BTS_NAVIGATION_SUCCESS) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 53;
    }

    /* An older caller's output allocation ends before the appended byte counter. */
    runtime_stats.struct_size =
        (uint32_t)offsetof(BtsNavigationEngineRuntimeStats, retained_payload_bytes);
    runtime_stats.retained_payload_bytes = UINT64_MAX;
    if (bts_navigation_engine_get_runtime_stats(engine, &runtime_stats) != BTS_NAVIGATION_SUCCESS
        || runtime_stats.retained_payload_bytes != UINT64_MAX) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 55;
    }
    runtime_stats.struct_size =
        (uint32_t)offsetof(BtsNavigationEngineRuntimeStats, cache_retained_bytes);
    runtime_stats.cache_retained_bytes = UINT64_MAX;
    if (bts_navigation_engine_get_runtime_stats(engine, &runtime_stats) != BTS_NAVIGATION_SUCCESS
        || runtime_stats.cache_retained_bytes != UINT64_MAX) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 54;
    }

    if (bts_navigation_engine_agent_destroy(engine, &agent) != BTS_NAVIGATION_SUCCESS
        || bts_navigation_engine_remove_region(engine, &region.handle) != BTS_NAVIGATION_SUCCESS) {
        bts_navigation_engine_destroy(engine);
        bts_navigation_volume_destroy(volume);
        return 47;
    }
    bts_navigation_engine_destroy(engine);
    bts_navigation_volume_destroy(volume);
    return 0;
}

static int test_runtime(void) {
    const BtsAabb bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    BtsNavigationVolumeCreateInfo create_info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    create_info.bounds = bounds;
    create_info.voxel_size = 1.0F;
    create_info.maximum_voxels = 64;
    BtsNavigationVolume* volume = NULL;
    if (bts_navigation_volume_create(&create_info, &volume) != BTS_NAVIGATION_SUCCESS
        || volume == NULL || bts_navigation_volume_id(volume) == 0)
        return 10;

    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = (BtsVec3){0.5F, 0.5F, 0.5F};
    query.goal = (BtsVec3){3.5F, 3.5F, 3.5F};
    query.preferred_clearance = 0.25F;
    query.clearance_weight = 0.1F;
    query.smoothing_subdivisions = 2;
    BtsNavigationPathQuery invalid_query = query;
    invalid_query.heuristic = (BtsNavigationHeuristic)99;
    BtsNavigationPath* invalid_path = NULL;
    if (bts_navigation_path_find(volume, &invalid_query, &invalid_path)
            != BTS_NAVIGATION_INVALID_ARGUMENT
        || invalid_path != NULL)
        return 111;
    BtsNavigationPath* path = NULL;
    if (bts_navigation_path_find(volume, &query, &path) != BTS_NAVIGATION_SUCCESS || path == NULL)
        return 11;
    BtsNavigationPathInfo path_info = BTS_NAVIGATION_PATH_INFO_INIT;
    uint64_t path_point_count = 0;
    if (bts_navigation_path_get_info(path, &path_info) != BTS_NAVIGATION_SUCCESS
        || bts_navigation_path_get_count(path, &path_point_count) != BTS_NAVIGATION_SUCCESS
        || path_point_count != path_info.point_count || path_info.point_count < 2
        || path_info.length <= 0.0F)
        return 12;

    BtsNavigationTrajectorySettings trajectory_settings = BTS_NAVIGATION_TRAJECTORY_SETTINGS_INIT;
    BtsNavigationTrajectory* trajectory = NULL;
    if (bts_navigation_trajectory_create(path, volume, &trajectory_settings, &trajectory)
            != BTS_NAVIGATION_SUCCESS
        || trajectory == NULL)
        return 13;
    BtsNavigationTrajectoryInfo trajectory_info = BTS_NAVIGATION_TRAJECTORY_INFO_INIT;
    BtsNavigationTrajectorySample trajectory_sample = BTS_NAVIGATION_TRAJECTORY_SAMPLE_INIT;
    if (bts_navigation_trajectory_get_info(trajectory, &trajectory_info) != BTS_NAVIGATION_SUCCESS
        || trajectory_info.length <= 0.0F
        || bts_navigation_trajectory_sample(
               trajectory, trajectory_info.length * 0.5F, &trajectory_sample)
               != BTS_NAVIGATION_SUCCESS)
        return 14;

    BtsNavigationAgentProfile agent = BTS_NAVIGATION_AGENT_PROFILE_INIT;
    BtsMovementControllerSettings controller_settings = BTS_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    BtsMovementController* controller = NULL;
    if (bts_movement_controller_create(&agent, &controller_settings, &controller)
            != BTS_NAVIGATION_SUCCESS
        || controller == NULL
        || bts_movement_controller_set_trajectory(controller, path, volume, &trajectory_settings)
               != BTS_NAVIGATION_SUCCESS)
        return 15;
    BtsMovementState movement = BTS_MOVEMENT_STATE_INIT;
    movement.position = query.start;
    BtsMovementCommand command = BTS_MOVEMENT_COMMAND_INIT;
    movement.support = UINT32_C(257);
    if (bts_movement_controller_update(controller, &movement, 0.1F, &command)
        != BTS_NAVIGATION_INVALID_ARGUMENT)
        return 116;
    // An older caller exposes only the vector prefix. Do not read its absent support tail.
    movement.struct_size = (uint32_t)offsetof(BtsMovementState, support);
    BtsMovementState* old_state =
        bts_test_copy_prefix(&movement, sizeof(movement), movement.struct_size);
    if (!old_state)
        return 117;
    const BtsNavigationStatus old_status =
        bts_movement_controller_update(controller, old_state, 0.1F, &command);
    free(old_state);
    if (old_status != BTS_NAVIGATION_SUCCESS || command.valid == 0 || command.desired_speed < 0.0F)
        return 16;
    BtsMovementProgress progress = BTS_MOVEMENT_PROGRESS_INIT;
    if (bts_movement_controller_get_progress(controller, &progress) != BTS_NAVIGATION_SUCCESS
        || progress.status != BTS_NAVIGATION_PROGRESSING
        || progress.path_point_index != command.path_point_index)
        return 112;

    BtsNavigationWorldCreateInfo world_info = BTS_NAVIGATION_WORLD_CREATE_INFO_INIT;
    BtsNavigationWorld* world = NULL;
    if (bts_navigation_world_create(&world_info, &world) != BTS_NAVIGATION_SUCCESS || world == NULL
        || bts_navigation_world_add_volume(world, volume) != BTS_NAVIGATION_SUCCESS)
        return 17;
    BtsNavigationSnapshot* snapshot = NULL;
    if (bts_navigation_world_capture_snapshot(world, &snapshot) != BTS_NAVIGATION_SUCCESS
        || snapshot == NULL)
        return 18;
    BtsNavigationSnapshotInfo snapshot_info = BTS_NAVIGATION_SNAPSHOT_INFO_INIT;
    if (bts_navigation_snapshot_get_info(snapshot, &snapshot_info) != BTS_NAVIGATION_SUCCESS
        || snapshot_info.volume_count != 1 || snapshot_info.generation < 2)
        return 19;

    BtsNavigationPath* snapshot_path = NULL;
    if (bts_navigation_snapshot_find_path(snapshot, &query, &snapshot_path)
            != BTS_NAVIGATION_SUCCESS
        || snapshot_path == NULL)
        return 20;

    BtsNavigationSchedulerCreateInfo scheduler_info = BTS_NAVIGATION_SCHEDULER_CREATE_INFO_INIT;
    scheduler_info.worker_count = 1;
    BtsNavigationScheduler* scheduler = NULL;
    if (bts_navigation_scheduler_create(&scheduler_info, &scheduler) != BTS_NAVIGATION_SUCCESS
        || scheduler == NULL)
        return 21;
    BtsNavigationAsyncQuery async_query = BTS_NAVIGATION_ASYNC_QUERY_INIT;
    async_query.path = query;
    // This checks ABI lifecycle, not performance. Keep it viable under memory instrumentation.
    const uint64_t async_test_budget_milliseconds = 30000;
    async_query.maximum_queue_wait_milliseconds = async_test_budget_milliseconds;
    async_query.maximum_runtime_milliseconds = async_test_budget_milliseconds;
    BtsNavigationQuery* async_handle = NULL;
    BtsNavigationPath* async_path = NULL;
    int result = 0;
    if (bts_navigation_scheduler_submit(scheduler, snapshot, &async_query, &async_handle)
            != BTS_NAVIGATION_SUCCESS
        || async_handle == NULL || bts_navigation_query_id(async_handle) == 0
        || bts_navigation_query_wait(async_handle, 2 * async_test_budget_milliseconds)
               != BTS_NAVIGATION_SUCCESS) {
        fputs("C API async submission/wait failed\n", stderr);
        result = 22;
        goto cleanup_async;
    }
    if (bts_navigation_query_get_result(async_handle, &async_path) != BTS_NAVIGATION_SUCCESS
        || async_path == NULL
        || bts_navigation_query_state(async_handle) != BTS_NAVIGATION_QUERY_SUCCEEDED) {
        fputs("C API async result/state failed\n", stderr);
        if (bts_navigation_query_state(async_handle) == BTS_NAVIGATION_QUERY_TIMED_OUT)
            fputs("C API async query exceeded its test deadline\n", stderr);
        result = 23;
        goto cleanup_async;
    }
    BtsNavigationSchedulerStats scheduler_stats = BTS_NAVIGATION_SCHEDULER_STATS_INIT;
    if (bts_navigation_scheduler_get_stats(scheduler, &scheduler_stats) != BTS_NAVIGATION_SUCCESS
        || scheduler_stats.submitted != 1 || scheduler_stats.completed != 1) {
        result = 24;
        goto cleanup_async;
    }

cleanup_async:
    bts_navigation_path_destroy(async_path);
    bts_navigation_query_destroy(async_handle);
    bts_navigation_scheduler_destroy(scheduler);
    bts_navigation_path_destroy(snapshot_path);
    bts_navigation_snapshot_destroy(snapshot);
    bts_navigation_world_destroy(world);
    bts_movement_controller_destroy(controller);
    bts_navigation_trajectory_destroy(trajectory);
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    return result;
}

static int test_legacy_entry_points(void) {
    const BtsAabb bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    BtsNavigationVolume* volume = NULL;
    if (bts_navigation_volume_create_empty(bounds, 1.0F, 64, &volume) != BTS_NAVIGATION_SUCCESS
        || volume == NULL)
        return 30;
    BtsNavigationPath* path = NULL;
    if (bts_navigation_find_path(
            volume, (BtsVec3){0.5F, 0.5F, 0.5F}, (BtsVec3){3.5F, 3.5F, 3.5F}, 0.0F, &path)
            != BTS_NAVIGATION_SUCCESS
        || path == NULL)
        return 31;
    BtsPathPoint point;
    const int valid = bts_navigation_path_point(path, 0, &point) == BTS_NAVIGATION_SUCCESS;
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    return valid ? 0 : 32;
}

static int test_ground_capture_budget(void) {
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    if (bts_native_get_version(&version) != BTS_NAVIGATION_SUCCESS)
        return 200;
    if ((version.capabilities & (BtsNativeCapabilityFlags)BTS_NATIVE_CAPABILITY_GROUND_STREAMING)
        == 0) {
        BtsGroundStreamingState unsupported = BTS_GROUND_STREAMING_STATE_INIT;
        return bts_navigation_engine_get_ground_stream_state(NULL, NULL, &unsupported)
                       == BTS_NAVIGATION_NOT_SUPPORTED
                   ? 0
                   : 203;
    }
    BtsNavigationEngineCreateInfo create = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine = NULL;
    if (bts_navigation_engine_create(&create, &engine) != BTS_NAVIGATION_SUCCESS)
        return 201;
    const BtsTriangle triangles[2] = {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}},
                                      {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}};
    const BtsAabb bounds = {{0, 0, -1}, {32, 32, 3}};
    BtsGroundNavigationSettings ground = BTS_GROUND_NAVIGATION_SETTINGS_INIT;
    BtsGroundStreamingSettings stream = BTS_GROUND_STREAMING_SETTINGS_INIT;
    stream.maximum_input_triangles = 1;
    BtsNavigationEngineRegionInfo region = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
    BtsGroundStreamingUpdate update = BTS_GROUND_STREAMING_UPDATE_INIT;
    int valid = bts_navigation_engine_build_ground_stream(
                    engine, triangles, 2, &bounds, &ground, &stream, &region, &update)
                    == BTS_NAVIGATION_BUDGET_EXCEEDED
                && update.input_triangle_count == 2 && update.active_tile_count == 0;
    valid = valid
            && bts_navigation_engine_build_ground_stream(
                   engine, NULL, 2, &bounds, &ground, &stream, &region, &update)
                   == BTS_NAVIGATION_INVALID_ARGUMENT;
    stream.maximum_input_triangles = 2;
    stream.coarse_cell_scale = 1;
    valid = valid
            && bts_navigation_engine_build_ground_stream(
                   engine, triangles, 2, &bounds, &ground, &stream, &region, &update)
                   == BTS_NAVIGATION_SUCCESS;
    BtsGroundStreamingState state = BTS_GROUND_STREAMING_STATE_INIT;
    valid = valid
            && bts_navigation_engine_get_ground_stream_state(engine, &region.handle, &state)
                   == BTS_NAVIGATION_SUCCESS
            && state.revision == update.revision
            && state.active_tile_count == update.active_tile_count && state.coarse_tile_count == 0
            && state.pending_refinement_count == 0
            && state.refinement_status == BTS_NAVIGATION_SUCCESS;
    state.struct_size = sizeof(uint32_t);
    state.revision = 123;
    valid = valid
            && bts_navigation_engine_get_ground_stream_state(engine, &region.handle, &state)
                   == BTS_NAVIGATION_INVALID_ARGUMENT
            && state.revision == 123;
    state.struct_size = sizeof(state);
    valid = valid
            && bts_navigation_engine_remove_region(engine, &region.handle) == BTS_NAVIGATION_SUCCESS
            && bts_navigation_engine_get_ground_stream_state(engine, &region.handle, &state)
                   == BTS_NAVIGATION_INVALID_ARGUMENT
            && state.revision == 123;
    bts_navigation_engine_destroy(engine);
    return valid ? 0 : 202;
}

static int test_check_accumulation(void) {
    // All initial states and sequences of three results: later checks must still run once.
    for (unsigned sequence = 0; sequence < 16; ++sequence) {
        int ok = sequence % 2U != 0;
        unsigned remaining = sequence / 2U;
        unsigned evaluations = 0;
        for (unsigned step = 0; step < 3; ++step) {
            const int condition = remaining % 2U != 0;
            remaining /= 2U;
            bts_test_accumulate(&ok, ++evaluations > 0 && condition);
            if (evaluations != step + 1U || (!condition && ok))
                return 0;
        }
        if (ok != (sequence == 15))
            return 0;
    }
    return 1;
}

static int test_observation_settings(void) {
    BtsNavigationEngineCreateInfo info = BTS_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    BtsNavigationEngine* engine = NULL;
    if (bts_navigation_engine_create(&info, &engine) != BTS_NAVIGATION_SUCCESS)
        return 0;
    BtsNavigationAgentProfile profile = BTS_NAVIGATION_AGENT_PROFILE_INIT;
    BtsMovementControllerSettings movement = BTS_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    BtsNavigationObservationSettings observation = BTS_NAVIGATION_OBSERVATION_SETTINGS_INIT;
    BtsNavigationEngineHandle agent = BTS_NAVIGATION_ENGINE_HANDLE_INVALID;
    observation.no_locomotion = 1;
    observation.replan_on_deviation = 1;
    int ok = bts_navigation_engine_agent_create_configured(
                 engine, &profile, &movement, &observation, &agent)
             == BTS_NAVIGATION_SUCCESS;
    if (ok)
        bts_test_accumulate(
            &ok, bts_navigation_engine_agent_destroy(engine, &agent) == BTS_NAVIGATION_SUCCESS);
    for (unsigned variant = 0; variant < 4; ++variant) {
        BtsNavigationObservationSettings invalid = observation;
        if (variant == 0)
            invalid.no_locomotion = 2;
        if (variant == 1)
            invalid.replan_on_deviation = 2;
        if (variant == 2)
            invalid.maximum_deviation = -1;
        if (variant == 3)
            invalid.replan_interval_seconds = 0;
        bts_test_accumulate(&ok,
                            bts_navigation_engine_agent_create_configured(
                                engine, &profile, &movement, &invalid, &agent)
                                    == BTS_NAVIGATION_INVALID_ARGUMENT
                                && agent.generation == 0);
    }
    bts_navigation_engine_destroy(engine);
    return ok;
}

static int test_incremental_modes(void) {
    BtsNavigationConnectivityGraph* graph = NULL;
    if (bts_navigation_connectivity_create(&graph) != BTS_NAVIGATION_SUCCESS)
        return 0;
    int ok = 1;
    for (uint32_t mode = BTS_INCREMENTAL_REVERSE_LPA; mode <= BTS_INCREMENTAL_BATCH_BELLMAN_FORD;
         ++mode) {
        BtsIncrementalSettings settings = BTS_INCREMENTAL_SETTINGS_INIT;
        settings.algorithm = mode;
        BtsNavigationIncremental* planner = NULL;
        bts_test_accumulate(&ok,
                            bts_navigation_incremental_create(graph, &settings, &planner)
                                    == BTS_NAVIGATION_SUCCESS
                                && planner != NULL);
        bts_navigation_incremental_destroy(planner);
    }
    BtsIncrementalSettings settings = BTS_INCREMENTAL_SETTINGS_INIT;
    settings.algorithm = UINT32_MAX;
    BtsNavigationIncremental* planner = NULL;
    bts_test_accumulate(&ok,
                        bts_navigation_incremental_create(graph, &settings, &planner)
                                == BTS_NAVIGATION_INVALID_ARGUMENT
                            && planner == NULL);
    // Allocate exactly the old ABI layout: the callee must not read the appended fields.
    settings.struct_size = (uint32_t)offsetof(BtsIncrementalSettings, algorithm);
    void* legacy = bts_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (legacy == NULL) {
        bts_navigation_connectivity_destroy(graph);
        return 0;
    }
    bts_test_accumulate(&ok,
                        bts_navigation_incremental_create(graph, legacy, &planner)
                                == BTS_NAVIGATION_SUCCESS
                            && planner != NULL);
    bts_navigation_incremental_destroy(planner);
    free(legacy);
    settings.struct_size++;
    bts_test_accumulate(&ok,
                        bts_navigation_incremental_create(graph, &settings, &planner)
                                == BTS_NAVIGATION_INVALID_ARGUMENT
                            && planner == NULL);
    // Later legacy prefixes also remain valid, with no appended ledger read.
    settings.algorithm = BTS_INCREMENTAL_D_STAR_LITE;
    const uint32_t prefixes[] = {40, 48, 56};
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
        settings.struct_size = prefixes[i];
        void* prefix = bts_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
        bts_test_accumulate(&ok, prefix != NULL);
        if (prefix) {
            bts_test_accumulate(&ok,
                                bts_navigation_incremental_create(graph, prefix, &planner)
                                        == BTS_NAVIGATION_SUCCESS
                                    && planner != NULL);
            bts_navigation_incremental_destroy(planner);
            free(prefix);
        }
    }
    settings.struct_size = sizeof(settings);
    BtsRetainedBudget* ledger = NULL;
    bts_test_accumulate(
        &ok, bts_navigation_retained_budget_create(1, &ledger) == BTS_NAVIGATION_SUCCESS);
    settings.memory_budget = ledger;
    bts_test_accumulate(&ok,
                        bts_navigation_incremental_create(graph, &settings, &planner)
                                == BTS_NAVIGATION_SUCCESS
                            && planner != NULL);
    bts_navigation_retained_budget_destroy(ledger);
    // The service retains the ledger even after its C handle is destroyed.
    bts_navigation_incremental_destroy(planner);
    BtsComputeCapabilities capabilities = BTS_COMPUTE_CAPABILITIES_INIT;
    bts_test_accumulate(&ok,
                        bts_navigation_compute_capabilities(
                            BTS_COMPUTE_CPU, BTS_INCREMENTAL_BATCH_BELLMAN_FORD, &capabilities)
                                == BTS_NAVIGATION_SUCCESS
                            && capabilities.status == BTS_NAVIGATION_SUCCESS
                            && (capabilities.flags & (uint32_t)BTS_COMPUTE_BINARY64_COSTS) != 0);
    bts_test_accumulate(&ok,
                        bts_navigation_compute_capabilities(
                            BTS_COMPUTE_VULKAN, BTS_INCREMENTAL_REVERSE_LPA, &capabilities)
                                == BTS_NAVIGATION_SUCCESS
                            && capabilities.status == BTS_NAVIGATION_NOT_SUPPORTED);
    settings.memory_budget = NULL;
    settings.compute_backend = BTS_COMPUTE_VULKAN;
    settings.algorithm = BTS_INCREMENTAL_REVERSE_LPA;
    bts_test_accumulate(&ok,
                        bts_navigation_incremental_create(graph, &settings, &planner)
                                == BTS_NAVIGATION_NOT_SUPPORTED
                            && planner == NULL);
    bts_navigation_connectivity_destroy(graph);
    return ok;
}

int main(void) {
    if (!test_incremental_modes())
        return EXIT_FAILURE;
    if (!test_observation_settings())
        return EXIT_FAILURE;
    if (!test_check_accumulation()) {
        fputs("C checks must run once after failures and preserve the accumulated result\n",
              stderr);
        return EXIT_FAILURE;
    }
    int result = test_version_and_dispatch();
    if (result != 0)
        return result;
    result = test_runtime();
    if (result != 0)
        return result;
    result = test_navigation_engine();
    if (result != 0)
        return result;
    result = test_ground_capture_budget();
    return result != 0 ? result : test_legacy_entry_points();
}
