#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

#include <stddef.h> // IWYU pragma: keep
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "c_api_test_buffer.h"
#include "c_api_test_check.h"

typedef struct ExtendedVersionInfo {
    RgnNativeVersionInfo base;
    uint64_t future_field;
} ExtendedVersionInfo;

static int test_version_and_dispatch(void) {
    RgnNativeVersionInfo version = RGN_NATIVE_VERSION_INFO_INIT;
    if (rgn_native_api_version() != RGN_NATIVE_ABI_VERSION_MAJOR
        || rgn_native_get_version(&version) != RGN_NAVIGATION_SUCCESS
        || version.api_major != RGN_NATIVE_ABI_VERSION_MAJOR
        || version.api_minor != RGN_NATIVE_ABI_VERSION_MINOR
        || version.product_major != RGN_PRODUCT_VERSION_MAJOR
        || version.product_minor != RGN_PRODUCT_VERSION_MINOR
        || (version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_ASYNC_QUERIES)
               == 0
        || (version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_MOVEMENT) == 0)
        return 1;

    ExtendedVersionInfo extended = {RGN_NATIVE_VERSION_INFO_INIT, UINT64_C(0)};
    extended.base.struct_size = (uint32_t)sizeof(extended);
    if (rgn_native_get_version(&extended.base) != RGN_NAVIGATION_SUCCESS)
        return 2;

    RgnNativeVersionInfo invalid = RGN_NATIVE_VERSION_INFO_INIT;
    invalid.struct_size = sizeof(uint32_t);
    if (rgn_native_get_version(&invalid) != RGN_NAVIGATION_INVALID_ARGUMENT)
        return 3;
    RgnErrorInfo error = RGN_ERROR_INFO_INIT;
    if (rgn_native_get_last_error(&error) != RGN_NAVIGATION_SUCCESS
        || error.status != RGN_NAVIGATION_INVALID_ARGUMENT || error.message[0] == '\0')
        return 4;

    RgnNativeApi api = RGN_NATIVE_API_INIT;
    if (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) != RGN_NAVIGATION_SUCCESS
        || api.abi_major != RGN_NATIVE_ABI_VERSION_MAJOR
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
        || (version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_ENGINE) == 0)
        return 5;
    if (rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR + 1U, &api)
        != RGN_NAVIGATION_INCOMPATIBLE_ABI)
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

static int test_motion_segments(const RgnMotionPlan* plan) {
    uint64_t count = 0;
    RgnMotionPlan* leaf = NULL;
    RgnMotionPlanSegmentInfo segment = RGN_MOTION_PLAN_SEGMENT_INFO_INIT;
    RgnMotionPlanActionInfo action = RGN_MOTION_PLAN_ACTION_INFO_INIT;
    RgnVec3 point = {0};
    int ok =
        rgn_motion_plan_get_segment_count(plan, &count) == RGN_NAVIGATION_SUCCESS && count == 1;
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_segment_count(NULL, &count) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_segment_count(plan, NULL) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_segment(plan, 0, &segment, &leaf)
                                == RGN_NAVIGATION_SUCCESS
                            && leaf != NULL && segment.provider != 0 && segment.has_departure == 0);
    rgn_motion_plan_destroy(leaf);
    leaf = NULL;
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_segment(plan, UINT64_MAX, &segment, &leaf)
                                == RGN_NAVIGATION_INVALID_ARGUMENT
                            && leaf == NULL);
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_segment(NULL, 0, &segment, &leaf)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_segment(plan, 0, NULL, &leaf) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_segment(plan, 0, &segment, NULL)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_departure(plan, 0, &action) == RGN_NAVIGATION_NOT_READY);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_departure(plan, 1, &action) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_departure(NULL, 0, &action) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_departure(plan, 0, NULL) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_departure_guide_point(plan, 0, 0, &point)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    segment.struct_size = sizeof(uint32_t);
    action.struct_size = sizeof(uint32_t);
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_segment(plan, 0, &segment, &leaf)
                            == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_departure(plan, 0, &action) == RGN_NAVIGATION_INVALID_ARGUMENT);
    return ok;
}

static int test_motion_diagnostics(RgnNavigationEngine* engine,
                                   const RgnNavigationEngineHandle* agent) {
    RgnMotionPlan* plan = NULL;
    if (rgn_navigation_engine_get_motion_plan(engine, agent, &plan) != RGN_NAVIGATION_SUCCESS)
        return 0;
    RgnMotionPlanDiagnostics info = RGN_MOTION_PLAN_DIAGNOSTICS_INIT;
    info.has_constraint_stamp = 1;
    info.constraint_domain = UINT64_MAX;
    info.constraint_source = UINT64_MAX;
    info.constraint_revision = UINT64_MAX;
    int ok =
        test_motion_segments(plan)
        && rgn_motion_plan_get_diagnostics(plan, &info) == RGN_NAVIGATION_SUCCESS
        && info.fitting_status == RGN_TRAJECTORY_FITTING_SUCCESS && info.has_constraint_stamp == 1
        && info.constraint_domain == RGN_NAVIGATION_DOMAIN_VOLUME && info.constraint_source != 0
        && info.constraint_source != UINT64_MAX && info.constraint_revision != UINT64_MAX;
    uint32_t status = RGN_MOTION_PLAN_INVALID;
    RgnNavigationTrajectoryInfo trajectory = RGN_NAVIGATION_TRAJECTORY_INFO_INIT;
    rgn_test_accumulate(
        &ok,
        rgn_motion_plan_get_info(plan, &status, &trajectory) == RGN_NAVIGATION_SUCCESS
            && status == RGN_MOTION_PLAN_CERTIFIED_PROVIDER && trajectory.sample_count > 1);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_diagnostics(NULL, &info) == RGN_NAVIGATION_INVALID_ARGUMENT);
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_diagnostics(plan, NULL) == RGN_NAVIGATION_INVALID_ARGUMENT);
    info.struct_version = UINT32_MAX;
    rgn_test_accumulate(
        &ok, rgn_motion_plan_get_diagnostics(plan, &info) == RGN_NAVIGATION_INVALID_ARGUMENT);
    // A real short allocation verifies rejection before touching absent output fields.
    const size_t prefix_size = offsetof(RgnMotionPlanDiagnostics, fitting_status);
    RgnMotionPlanDiagnostics prefix_source = RGN_MOTION_PLAN_DIAGNOSTICS_INIT;
    prefix_source.struct_size = (uint32_t)prefix_size;
    RgnMotionPlanDiagnostics* short_info =
        rgn_test_copy_prefix(&prefix_source, sizeof(prefix_source), prefix_size);
    if (short_info) {
        rgn_test_accumulate(&ok,
                            rgn_motion_plan_get_diagnostics(plan, short_info)
                                == RGN_NAVIGATION_INVALID_ARGUMENT);
        free(short_info);
    } else {
        ok = 0;
    }
    struct ExtendedDiagnostics {
        RgnMotionPlanDiagnostics base;
        uint64_t sentinel;
    } extended = {RGN_MOTION_PLAN_DIAGNOSTICS_INIT, UINT64_MAX};
    extended.base.struct_size = sizeof(extended);
    rgn_test_accumulate(&ok,
                        rgn_motion_plan_get_diagnostics(plan, &extended.base)
                                == RGN_NAVIGATION_SUCCESS
                            && extended.sentinel == UINT64_MAX);
    rgn_motion_plan_destroy(plan);
    return ok;
}

static int test_navigation_engine(void) {
    const RgnAabb bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    RgnNavigationVolumeCreateInfo volume_info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    volume_info.bounds = bounds;
    volume_info.voxel_size = 1.0F;
    volume_info.maximum_voxels = 64;
    RgnNavigationVolume* volume = NULL;
    if (rgn_navigation_volume_create(&volume_info, &volume) != RGN_NAVIGATION_SUCCESS)
        return 40;

    RgnNavigationEngineCreateInfo engine_info = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine = NULL;
    if (rgn_navigation_engine_create(&engine_info, &engine) != RGN_NAVIGATION_SUCCESS
        || engine == NULL) {
        rgn_navigation_volume_destroy(volume);
        return 41;
    }

    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    if (rgn_navigation_engine_add_volume(engine, volume, &region) != RGN_NAVIGATION_SUCCESS
        || region.handle.generation == 0) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 42;
    }

    RgnNavigationEngineRegionInfo built_region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    if (rgn_navigation_engine_build_volume(engine, NULL, 0, &volume_info, &built_region)
            != RGN_NAVIGATION_SUCCESS
        || built_region.handle.generation == 0) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 49;
    }

    RgnNavigationConnection connection = RGN_NAVIGATION_CONNECTION_INIT;
    connection.from_region = region.handle;
    connection.to_region = built_region.handle;
    connection.entry = (RgnVec3){0.5F, 0.5F, 0.5F};
    connection.exit = (RgnVec3){0.5F, 0.5F, 0.5F};
    connection.action = stable_identifier("test.transition");
    uint64_t link = 0;
    if (rgn_navigation_engine_connect_regions(engine, &connection, &link) != RGN_NAVIGATION_SUCCESS
        || link == 0) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 50;
    }

    const uint64_t volume_domain = RGN_NAVIGATION_DOMAIN_VOLUME;
    RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    profile.domains = &volume_domain;
    profile.domain_count = 1;
    RgnMovementControllerSettings movement_info = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnNavigationEngineHandle agent = RGN_NAVIGATION_ENGINE_HANDLE_INVALID;
    if (rgn_navigation_engine_agent_create(engine, &profile, &movement_info, &agent)
            != RGN_NAVIGATION_SUCCESS
        || agent.generation == 0) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 43;
    }

    const RgnVec3 start = {0.5F, 0.5F, 0.5F};
    const RgnVec3 goal = {3.5F, 3.5F, 3.5F};
    RgnNavigationPathQuery configured_query = RGN_NAVIGATION_PATH_QUERY_INIT;
    configured_query.start = start;
    configured_query.goal = goal;
    configured_query.preferred_clearance = 0.25F;
    configured_query.clearance_weight = 1.0F;
    configured_query.smoothing_subdivisions = 2;
    RgnNavigationEngineStartInfo started = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    if (rgn_navigation_engine_navigate_query(engine, &agent, &configured_query, &started)
            != RGN_NAVIGATION_SUCCESS
        || started.request_id == 0) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 44;
    }

    if (!test_motion_diagnostics(engine, &agent)) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 51;
    }
    RgnNavigationPath* route = NULL;
    RgnNavigationEngineFrame frame = RGN_NAVIGATION_ENGINE_FRAME_INIT;
    if (rgn_navigation_engine_get_route(engine, &agent, &route) != RGN_NAVIGATION_SUCCESS
        || route == NULL
        || rgn_navigation_engine_get_status(engine, &agent, &frame) != RGN_NAVIGATION_SUCCESS
        || frame.request_id != started.request_id) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 45;
    }

    RgnMovementState movement = RGN_MOVEMENT_STATE_INIT;
    movement.position = start;
    movement.support = UINT32_C(257);
    if (rgn_navigation_engine_update(engine, &agent, &movement, 0.1F, &frame)
        != RGN_NAVIGATION_INVALID_ARGUMENT)
        return 146;
    movement.struct_size = (uint32_t)offsetof(RgnMovementState, support);
    RgnMovementState* old_state =
        rgn_test_copy_prefix(&movement, sizeof(movement), movement.struct_size);
    if (!old_state)
        return 147;
    const RgnNavigationStatus old_status =
        rgn_navigation_engine_update(engine, &agent, old_state, 0.1F, &frame);
    free(old_state);
    if (old_status != RGN_NAVIGATION_SUCCESS || frame.movement.valid == 0
        || frame.progress.status != RGN_NAVIGATION_PROGRESSING) {
        rgn_navigation_path_destroy(route);
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 46;
    }

    rgn_navigation_path_destroy(route);
    const RgnVec3 async_goal = {2.5F, 2.5F, 2.5F};
    RgnNavigationEngineRequest* async_request = NULL;
    RgnNavigationEngineStartInfo async_result = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    if (rgn_navigation_engine_navigate_async(engine, &agent, &start, &async_goal, &async_request)
            != RGN_NAVIGATION_SUCCESS
        || async_request == NULL || rgn_navigation_engine_request_id(async_request) == 0
        || rgn_navigation_engine_request_wait(async_request, UINT64_C(2000))
               != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_engine_request_get_result(async_request, &async_result)
               != RGN_NAVIGATION_SUCCESS
        || async_result.request_id == 0) {
        rgn_navigation_engine_request_destroy(async_request);
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 51;
    }
    rgn_navigation_engine_request_destroy(async_request);

    const RgnVec3 waypoints[] = {{1.5F, 1.5F, 1.5F}, {2.5F, 2.5F, 2.5F}};
    RgnNavigationEngineStartInfo waypoint_start = RGN_NAVIGATION_ENGINE_START_INFO_INIT;
    const RgnVec3 appended = {3.5F, 2.5F, 2.5F};
    if (rgn_navigation_engine_navigate_through(
            engine, &agent, &start, waypoints, 2, &waypoint_start)
            != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_engine_append_destination(engine, &agent, &appended)
               != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_engine_notify_changed(engine, &bounds) != RGN_NAVIGATION_SUCCESS) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 52;
    }

    RgnNavigationTemporaryObstacleObservation obstacle =
        RGN_NAVIGATION_TEMPORARY_OBSTACLE_OBSERVATION_INIT;
    obstacle.id = 1;
    obstacle.bounds = (RgnAabb){{1.0F, 1.0F, 1.0F}, {2.0F, 2.0F, 2.0F}};
    obstacle.delta_seconds = engine_info.stationary_obstacle_seconds;
    RgnNavigationTemporaryObstacleState obstacle_state = RGN_NAVIGATION_TEMPORARY_OBSTACLE_ABSENT;
    RgnNavigationEngineRuntimeStats runtime_stats = RGN_NAVIGATION_ENGINE_RUNTIME_STATS_INIT;
    if (rgn_navigation_engine_observe_temporary_obstacle(engine, &obstacle, &obstacle_state)
            != RGN_NAVIGATION_SUCCESS
        || obstacle_state != RGN_NAVIGATION_TEMPORARY_OBSTACLE_INTEGRATED
        || rgn_navigation_engine_get_runtime_stats(engine, &runtime_stats) != RGN_NAVIGATION_SUCCESS
        || runtime_stats.local_invalidations == 0
        || rgn_navigation_engine_remove_temporary_obstacle(engine, obstacle.id)
               != RGN_NAVIGATION_SUCCESS) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 53;
    }

    /* An older caller's output allocation ends before the appended byte counter. */
    runtime_stats.struct_size =
        (uint32_t)offsetof(RgnNavigationEngineRuntimeStats, retained_payload_bytes);
    runtime_stats.retained_payload_bytes = UINT64_MAX;
    if (rgn_navigation_engine_get_runtime_stats(engine, &runtime_stats) != RGN_NAVIGATION_SUCCESS
        || runtime_stats.retained_payload_bytes != UINT64_MAX) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 55;
    }
    runtime_stats.struct_size =
        (uint32_t)offsetof(RgnNavigationEngineRuntimeStats, cache_retained_bytes);
    runtime_stats.cache_retained_bytes = UINT64_MAX;
    if (rgn_navigation_engine_get_runtime_stats(engine, &runtime_stats) != RGN_NAVIGATION_SUCCESS
        || runtime_stats.cache_retained_bytes != UINT64_MAX) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 54;
    }

    if (rgn_navigation_engine_agent_destroy(engine, &agent) != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_engine_remove_region(engine, &region.handle) != RGN_NAVIGATION_SUCCESS) {
        rgn_navigation_engine_destroy(engine);
        rgn_navigation_volume_destroy(volume);
        return 47;
    }
    rgn_navigation_engine_destroy(engine);
    rgn_navigation_volume_destroy(volume);
    return 0;
}

static int test_runtime(void) {
    const RgnAabb bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    RgnNavigationVolumeCreateInfo create_info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    create_info.bounds = bounds;
    create_info.voxel_size = 1.0F;
    create_info.maximum_voxels = 64;
    RgnNavigationVolume* volume = NULL;
    if (rgn_navigation_volume_create(&create_info, &volume) != RGN_NAVIGATION_SUCCESS
        || volume == NULL || rgn_navigation_volume_id(volume) == 0)
        return 10;

    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = (RgnVec3){0.5F, 0.5F, 0.5F};
    query.goal = (RgnVec3){3.5F, 3.5F, 3.5F};
    query.preferred_clearance = 0.25F;
    query.clearance_weight = 0.1F;
    query.smoothing_subdivisions = 2;
    RgnNavigationPathQuery invalid_query = query;
    invalid_query.heuristic = (RgnNavigationHeuristic)99;
    RgnNavigationPath* invalid_path = NULL;
    if (rgn_navigation_path_find(volume, &invalid_query, &invalid_path)
            != RGN_NAVIGATION_INVALID_ARGUMENT
        || invalid_path != NULL)
        return 111;
    RgnNavigationPath* path = NULL;
    if (rgn_navigation_path_find(volume, &query, &path) != RGN_NAVIGATION_SUCCESS || path == NULL)
        return 11;
    RgnNavigationPathInfo path_info = RGN_NAVIGATION_PATH_INFO_INIT;
    uint64_t path_point_count = 0;
    if (rgn_navigation_path_get_info(path, &path_info) != RGN_NAVIGATION_SUCCESS
        || rgn_navigation_path_get_count(path, &path_point_count) != RGN_NAVIGATION_SUCCESS
        || path_point_count != path_info.point_count || path_info.point_count < 2
        || path_info.length <= 0.0F)
        return 12;

    RgnNavigationTrajectorySettings trajectory_settings = RGN_NAVIGATION_TRAJECTORY_SETTINGS_INIT;
    RgnNavigationTrajectory* trajectory = NULL;
    if (rgn_navigation_trajectory_create(path, volume, &trajectory_settings, &trajectory)
            != RGN_NAVIGATION_SUCCESS
        || trajectory == NULL)
        return 13;
    RgnNavigationTrajectoryInfo trajectory_info = RGN_NAVIGATION_TRAJECTORY_INFO_INIT;
    RgnNavigationTrajectorySample trajectory_sample = RGN_NAVIGATION_TRAJECTORY_SAMPLE_INIT;
    if (rgn_navigation_trajectory_get_info(trajectory, &trajectory_info) != RGN_NAVIGATION_SUCCESS
        || trajectory_info.length <= 0.0F
        || rgn_navigation_trajectory_sample(
               trajectory, trajectory_info.length * 0.5F, &trajectory_sample)
               != RGN_NAVIGATION_SUCCESS)
        return 14;

    RgnNavigationAgentProfile agent = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementControllerSettings controller_settings = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnMovementController* controller = NULL;
    if (rgn_movement_controller_create(&agent, &controller_settings, &controller)
            != RGN_NAVIGATION_SUCCESS
        || controller == NULL
        || rgn_movement_controller_set_trajectory(controller, path, volume, &trajectory_settings)
               != RGN_NAVIGATION_SUCCESS)
        return 15;
    RgnMovementState movement = RGN_MOVEMENT_STATE_INIT;
    movement.position = query.start;
    RgnMovementCommand command = RGN_MOVEMENT_COMMAND_INIT;
    movement.support = UINT32_C(257);
    if (rgn_movement_controller_update(controller, &movement, 0.1F, &command)
        != RGN_NAVIGATION_INVALID_ARGUMENT)
        return 116;
    // An older caller exposes only the vector prefix. Do not read its absent support tail.
    movement.struct_size = (uint32_t)offsetof(RgnMovementState, support);
    RgnMovementState* old_state =
        rgn_test_copy_prefix(&movement, sizeof(movement), movement.struct_size);
    if (!old_state)
        return 117;
    const RgnNavigationStatus old_status =
        rgn_movement_controller_update(controller, old_state, 0.1F, &command);
    free(old_state);
    if (old_status != RGN_NAVIGATION_SUCCESS || command.valid == 0 || command.desired_speed < 0.0F)
        return 16;
    RgnMovementProgress progress = RGN_MOVEMENT_PROGRESS_INIT;
    if (rgn_movement_controller_get_progress(controller, &progress) != RGN_NAVIGATION_SUCCESS
        || progress.status != RGN_NAVIGATION_PROGRESSING
        || progress.path_point_index != command.path_point_index)
        return 112;

    RgnNavigationWorldCreateInfo world_info = RGN_NAVIGATION_WORLD_CREATE_INFO_INIT;
    RgnNavigationWorld* world = NULL;
    if (rgn_navigation_world_create(&world_info, &world) != RGN_NAVIGATION_SUCCESS || world == NULL
        || rgn_navigation_world_add_volume(world, volume) != RGN_NAVIGATION_SUCCESS)
        return 17;
    RgnNavigationSnapshot* snapshot = NULL;
    if (rgn_navigation_world_capture_snapshot(world, &snapshot) != RGN_NAVIGATION_SUCCESS
        || snapshot == NULL)
        return 18;
    RgnNavigationSnapshotInfo snapshot_info = RGN_NAVIGATION_SNAPSHOT_INFO_INIT;
    if (rgn_navigation_snapshot_get_info(snapshot, &snapshot_info) != RGN_NAVIGATION_SUCCESS
        || snapshot_info.volume_count != 1 || snapshot_info.generation < 2)
        return 19;

    RgnNavigationPath* snapshot_path = NULL;
    if (rgn_navigation_snapshot_find_path(snapshot, &query, &snapshot_path)
            != RGN_NAVIGATION_SUCCESS
        || snapshot_path == NULL)
        return 20;

    RgnNavigationSchedulerCreateInfo scheduler_info = RGN_NAVIGATION_SCHEDULER_CREATE_INFO_INIT;
    scheduler_info.worker_count = 1;
    RgnNavigationScheduler* scheduler = NULL;
    if (rgn_navigation_scheduler_create(&scheduler_info, &scheduler) != RGN_NAVIGATION_SUCCESS
        || scheduler == NULL)
        return 21;
    RgnNavigationAsyncQuery async_query = RGN_NAVIGATION_ASYNC_QUERY_INIT;
    async_query.path = query;
    // This checks ABI lifecycle, not performance. Keep it viable under memory instrumentation.
    const uint64_t async_test_budget_milliseconds = 30000;
    async_query.maximum_queue_wait_milliseconds = async_test_budget_milliseconds;
    async_query.maximum_runtime_milliseconds = async_test_budget_milliseconds;
    RgnNavigationQuery* async_handle = NULL;
    RgnNavigationPath* async_path = NULL;
    int result = 0;
    if (rgn_navigation_scheduler_submit(scheduler, snapshot, &async_query, &async_handle)
            != RGN_NAVIGATION_SUCCESS
        || async_handle == NULL || rgn_navigation_query_id(async_handle) == 0
        || rgn_navigation_query_wait(async_handle, 2 * async_test_budget_milliseconds)
               != RGN_NAVIGATION_SUCCESS) {
        fputs("C API async submission/wait failed\n", stderr);
        result = 22;
        goto cleanup_async;
    }
    if (rgn_navigation_query_get_result(async_handle, &async_path) != RGN_NAVIGATION_SUCCESS
        || async_path == NULL
        || rgn_navigation_query_state(async_handle) != RGN_NAVIGATION_QUERY_SUCCEEDED) {
        fputs("C API async result/state failed\n", stderr);
        if (rgn_navigation_query_state(async_handle) == RGN_NAVIGATION_QUERY_TIMED_OUT)
            fputs("C API async query exceeded its test deadline\n", stderr);
        result = 23;
        goto cleanup_async;
    }
    RgnNavigationSchedulerStats scheduler_stats = RGN_NAVIGATION_SCHEDULER_STATS_INIT;
    if (rgn_navigation_scheduler_get_stats(scheduler, &scheduler_stats) != RGN_NAVIGATION_SUCCESS
        || scheduler_stats.submitted != 1 || scheduler_stats.completed != 1) {
        result = 24;
        goto cleanup_async;
    }

cleanup_async:
    rgn_navigation_path_destroy(async_path);
    rgn_navigation_query_destroy(async_handle);
    rgn_navigation_scheduler_destroy(scheduler);
    rgn_navigation_path_destroy(snapshot_path);
    rgn_navigation_snapshot_destroy(snapshot);
    rgn_navigation_world_destroy(world);
    rgn_movement_controller_destroy(controller);
    rgn_navigation_trajectory_destroy(trajectory);
    rgn_navigation_path_destroy(path);
    rgn_navigation_volume_destroy(volume);
    return result;
}

static int test_legacy_entry_points(void) {
    const RgnAabb bounds = {{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}};
    RgnNavigationVolume* volume = NULL;
    if (rgn_navigation_volume_create_empty(bounds, 1.0F, 64, &volume) != RGN_NAVIGATION_SUCCESS
        || volume == NULL)
        return 30;
    RgnNavigationPath* path = NULL;
    if (rgn_navigation_find_path(
            volume, (RgnVec3){0.5F, 0.5F, 0.5F}, (RgnVec3){3.5F, 3.5F, 3.5F}, 0.0F, &path)
            != RGN_NAVIGATION_SUCCESS
        || path == NULL)
        return 31;
    RgnPathPoint point;
    const int valid = rgn_navigation_path_point(path, 0, &point) == RGN_NAVIGATION_SUCCESS;
    rgn_navigation_path_destroy(path);
    rgn_navigation_volume_destroy(volume);
    return valid ? 0 : 32;
}

static int test_ground_capture_budget(void) {
    RgnNativeVersionInfo version = RGN_NATIVE_VERSION_INFO_INIT;
    if (rgn_native_get_version(&version) != RGN_NAVIGATION_SUCCESS)
        return 200;
    if ((version.capabilities & (RgnNativeCapabilityFlags)RGN_NATIVE_CAPABILITY_GROUND_STREAMING)
        == 0) {
        RgnGroundStreamingState unsupported = RGN_GROUND_STREAMING_STATE_INIT;
        return rgn_navigation_engine_get_ground_stream_state(NULL, NULL, &unsupported)
                       == RGN_NAVIGATION_NOT_SUPPORTED
                   ? 0
                   : 203;
    }
    RgnNavigationEngineCreateInfo create = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine = NULL;
    if (rgn_navigation_engine_create(&create, &engine) != RGN_NAVIGATION_SUCCESS)
        return 201;
    const RgnTriangle triangles[2] = {{{0, 0, 0}, {32, 32, 0}, {0, 32, 0}},
                                      {{0, 0, 0}, {32, 0, 0}, {32, 32, 0}}};
    const RgnAabb bounds = {{0, 0, -1}, {32, 32, 3}};
    RgnGroundNavigationSettings ground = RGN_GROUND_NAVIGATION_SETTINGS_INIT;
    RgnGroundStreamingSettings stream = RGN_GROUND_STREAMING_SETTINGS_INIT;
    stream.maximum_input_triangles = 1;
    RgnNavigationEngineRegionInfo region = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
    RgnGroundStreamingUpdate update = RGN_GROUND_STREAMING_UPDATE_INIT;
    int valid = rgn_navigation_engine_build_ground_stream(
                    engine, triangles, 2, &bounds, &ground, &stream, &region, &update)
                    == RGN_NAVIGATION_BUDGET_EXCEEDED
                && update.input_triangle_count == 2 && update.active_tile_count == 0;
    valid = valid
            && rgn_navigation_engine_build_ground_stream(
                   engine, NULL, 2, &bounds, &ground, &stream, &region, &update)
                   == RGN_NAVIGATION_INVALID_ARGUMENT;
    stream.maximum_input_triangles = 2;
    stream.coarse_cell_scale = 1;
    valid = valid
            && rgn_navigation_engine_build_ground_stream(
                   engine, triangles, 2, &bounds, &ground, &stream, &region, &update)
                   == RGN_NAVIGATION_SUCCESS;
    RgnGroundStreamingState state = RGN_GROUND_STREAMING_STATE_INIT;
    valid = valid
            && rgn_navigation_engine_get_ground_stream_state(engine, &region.handle, &state)
                   == RGN_NAVIGATION_SUCCESS
            && state.revision == update.revision
            && state.active_tile_count == update.active_tile_count && state.coarse_tile_count == 0
            && state.pending_refinement_count == 0
            && state.refinement_status == RGN_NAVIGATION_SUCCESS;
    state.struct_size = sizeof(uint32_t);
    state.revision = 123;
    valid = valid
            && rgn_navigation_engine_get_ground_stream_state(engine, &region.handle, &state)
                   == RGN_NAVIGATION_INVALID_ARGUMENT
            && state.revision == 123;
    state.struct_size = sizeof(state);
    valid = valid
            && rgn_navigation_engine_remove_region(engine, &region.handle) == RGN_NAVIGATION_SUCCESS
            && rgn_navigation_engine_get_ground_stream_state(engine, &region.handle, &state)
                   == RGN_NAVIGATION_INVALID_ARGUMENT
            && state.revision == 123;
    rgn_navigation_engine_destroy(engine);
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
            rgn_test_accumulate(&ok, ++evaluations > 0 && condition);
            if (evaluations != step + 1U || (!condition && ok))
                return 0;
        }
        if (ok != (sequence == 15))
            return 0;
    }
    return 1;
}

static int test_observation_settings(void) {
    RgnNavigationEngineCreateInfo info = RGN_NAVIGATION_ENGINE_CREATE_INFO_INIT;
    RgnNavigationEngine* engine = NULL;
    if (rgn_navigation_engine_create(&info, &engine) != RGN_NAVIGATION_SUCCESS)
        return 0;
    RgnNavigationAgentProfile profile = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    RgnNavigationObservationSettings observation = RGN_NAVIGATION_OBSERVATION_SETTINGS_INIT;
    RgnNavigationEngineHandle agent = RGN_NAVIGATION_ENGINE_HANDLE_INVALID;
    observation.no_locomotion = 1;
    observation.replan_on_deviation = 1;
    int ok = rgn_navigation_engine_agent_create_configured(
                 engine, &profile, &movement, &observation, &agent)
             == RGN_NAVIGATION_SUCCESS;
    if (ok)
        rgn_test_accumulate(
            &ok, rgn_navigation_engine_agent_destroy(engine, &agent) == RGN_NAVIGATION_SUCCESS);
    for (unsigned variant = 0; variant < 4; ++variant) {
        RgnNavigationObservationSettings invalid = observation;
        if (variant == 0)
            invalid.no_locomotion = 2;
        if (variant == 1)
            invalid.replan_on_deviation = 2;
        if (variant == 2)
            invalid.maximum_deviation = -1;
        if (variant == 3)
            invalid.replan_interval_seconds = 0;
        rgn_test_accumulate(&ok,
                            rgn_navigation_engine_agent_create_configured(
                                engine, &profile, &movement, &invalid, &agent)
                                    == RGN_NAVIGATION_INVALID_ARGUMENT
                                && agent.generation == 0);
    }
    rgn_navigation_engine_destroy(engine);
    return ok;
}

static int test_incremental_modes(void) {
    RgnNavigationConnectivityGraph* graph = NULL;
    if (rgn_navigation_connectivity_create(&graph) != RGN_NAVIGATION_SUCCESS)
        return 0;
    int ok = 1;
    for (uint32_t mode = RGN_INCREMENTAL_REVERSE_LPA; mode <= RGN_INCREMENTAL_BATCH_BELLMAN_FORD;
         ++mode) {
        RgnIncrementalSettings settings = RGN_INCREMENTAL_SETTINGS_INIT;
        settings.algorithm = mode;
        RgnNavigationIncremental* planner = NULL;
        rgn_test_accumulate(&ok,
                            rgn_navigation_incremental_create(graph, &settings, &planner)
                                    == RGN_NAVIGATION_SUCCESS
                                && planner != NULL);
        rgn_navigation_incremental_destroy(planner);
    }
    RgnIncrementalSettings settings = RGN_INCREMENTAL_SETTINGS_INIT;
    settings.algorithm = UINT32_MAX;
    RgnNavigationIncremental* planner = NULL;
    rgn_test_accumulate(&ok,
                        rgn_navigation_incremental_create(graph, &settings, &planner)
                                == RGN_NAVIGATION_INVALID_ARGUMENT
                            && planner == NULL);
    // Allocate exactly the old ABI layout: the callee must not read the appended fields.
    settings.struct_size = (uint32_t)offsetof(RgnIncrementalSettings, algorithm);
    void* legacy = rgn_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
    if (legacy == NULL) {
        rgn_navigation_connectivity_destroy(graph);
        return 0;
    }
    rgn_test_accumulate(&ok,
                        rgn_navigation_incremental_create(graph, legacy, &planner)
                                == RGN_NAVIGATION_SUCCESS
                            && planner != NULL);
    rgn_navigation_incremental_destroy(planner);
    free(legacy);
    settings.struct_size++;
    rgn_test_accumulate(&ok,
                        rgn_navigation_incremental_create(graph, &settings, &planner)
                                == RGN_NAVIGATION_INVALID_ARGUMENT
                            && planner == NULL);
    // Later legacy prefixes also remain valid, with no appended ledger read.
    settings.algorithm = RGN_INCREMENTAL_D_STAR_LITE;
    const uint32_t prefixes[] = {40, 48, 56};
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
        settings.struct_size = prefixes[i];
        void* prefix = rgn_test_copy_prefix(&settings, sizeof(settings), settings.struct_size);
        rgn_test_accumulate(&ok, prefix != NULL);
        if (prefix) {
            rgn_test_accumulate(&ok,
                                rgn_navigation_incremental_create(graph, prefix, &planner)
                                        == RGN_NAVIGATION_SUCCESS
                                    && planner != NULL);
            rgn_navigation_incremental_destroy(planner);
            free(prefix);
        }
    }
    settings.struct_size = sizeof(settings);
    RgnRetainedBudget* ledger = NULL;
    rgn_test_accumulate(
        &ok, rgn_navigation_retained_budget_create(1, &ledger) == RGN_NAVIGATION_SUCCESS);
    settings.memory_budget = ledger;
    rgn_test_accumulate(&ok,
                        rgn_navigation_incremental_create(graph, &settings, &planner)
                                == RGN_NAVIGATION_SUCCESS
                            && planner != NULL);
    rgn_navigation_retained_budget_destroy(ledger);
    // The service retains the ledger even after its C handle is destroyed.
    rgn_navigation_incremental_destroy(planner);
    RgnComputeCapabilities capabilities = RGN_COMPUTE_CAPABILITIES_INIT;
    rgn_test_accumulate(&ok,
                        rgn_navigation_compute_capabilities(
                            RGN_COMPUTE_CPU, RGN_INCREMENTAL_BATCH_BELLMAN_FORD, &capabilities)
                                == RGN_NAVIGATION_SUCCESS
                            && capabilities.status == RGN_NAVIGATION_SUCCESS
                            && (capabilities.flags & (uint32_t)RGN_COMPUTE_BINARY64_COSTS) != 0);
    rgn_test_accumulate(&ok,
                        rgn_navigation_compute_capabilities(
                            RGN_COMPUTE_VULKAN, RGN_INCREMENTAL_REVERSE_LPA, &capabilities)
                                == RGN_NAVIGATION_SUCCESS
                            && capabilities.status == RGN_NAVIGATION_NOT_SUPPORTED);
    settings.memory_budget = NULL;
    settings.compute_backend = RGN_COMPUTE_VULKAN;
    settings.algorithm = RGN_INCREMENTAL_REVERSE_LPA;
    rgn_test_accumulate(&ok,
                        rgn_navigation_incremental_create(graph, &settings, &planner)
                                == RGN_NAVIGATION_NOT_SUPPORTED
                            && planner == NULL);
    rgn_navigation_connectivity_destroy(graph);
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
