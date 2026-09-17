#include <beyond_the_stars/ffi/native_api_internal.h>

#include <algorithm>
#include <cstring>

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL bts_native_get_api(uint32_t requested_abi_major,
                                                       BtsNativeApi* output_api) {
    using namespace beyond_the_stars::ffi_detail;
    if (!validStructure(output_api, sizeof(BtsStructureHeader)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid API dispatch structure");
    if (requested_abi_major != BTS_NATIVE_ABI_VERSION_MAJOR)
        return fail(BTS_NAVIGATION_INCOMPATIBLE_ABI, "requested ABI major is incompatible");

    BtsNativeApi api = BTS_NATIVE_API_INIT;
    api.abi_major = BTS_NATIVE_ABI_VERSION_MAJOR;
    api.abi_minor = BTS_NATIVE_ABI_VERSION_MINOR;
    api.abi_patch = BTS_NATIVE_ABI_VERSION_PATCH;
    BtsNativeVersionInfo version = BTS_NATIVE_VERSION_INFO_INIT;
    static_cast<void>(bts_native_get_version(&version));
    api.capabilities = version.capabilities;
    api.api_version = &bts_native_api_version;
    api.get_version = &bts_native_get_version;
    api.get_last_error = &bts_native_get_last_error;
    api.volume_create = &bts_navigation_volume_create;
    api.volume_destroy = &bts_navigation_volume_destroy;
    api.volume_id = &bts_navigation_volume_id;
    api.volume_set_occupied = &bts_navigation_volume_set_occupied;
    api.path_find = &bts_navigation_path_find;
    api.path_destroy = &bts_navigation_path_destroy;
    api.path_get_count = &bts_navigation_path_get_count;
    api.path_get_point = &bts_navigation_path_get_point;
    api.path_get_info = &bts_navigation_path_get_info;
    api.world_create = &bts_navigation_world_create;
    api.world_destroy = &bts_navigation_world_destroy;
    api.world_add_volume = &bts_navigation_world_add_volume;
    api.world_remove_volume = &bts_navigation_world_remove_volume;
    api.world_capture_snapshot = &bts_navigation_world_capture_snapshot;
    api.snapshot_destroy = &bts_navigation_snapshot_destroy;
    api.snapshot_get_info = &bts_navigation_snapshot_get_info;
    api.snapshot_find_path = &bts_navigation_snapshot_find_path;
    api.scheduler_create = &bts_navigation_scheduler_create;
    api.scheduler_destroy = &bts_navigation_scheduler_destroy;
    api.scheduler_submit = &bts_navigation_scheduler_submit;
    api.scheduler_get_stats = &bts_navigation_scheduler_get_stats;
    api.query_destroy = &bts_navigation_query_destroy;
    api.query_id = &bts_navigation_query_id;
    api.query_state = &bts_navigation_query_state;
    api.query_cancel = &bts_navigation_query_cancel;
    api.query_wait = &bts_navigation_query_wait;
    api.query_get_result = &bts_navigation_query_get_result;
    api.trajectory_create = &bts_navigation_trajectory_create;
    api.trajectory_destroy = &bts_navigation_trajectory_destroy;
    api.trajectory_get_info = &bts_navigation_trajectory_get_info;
    api.trajectory_sample = &bts_navigation_trajectory_sample;
    api.movement_create = &bts_movement_controller_create;
    api.movement_destroy = &bts_movement_controller_destroy;
    api.movement_set_path = &bts_movement_controller_set_path;
    api.movement_set_trajectory = &bts_movement_controller_set_trajectory;
    api.movement_update = &bts_movement_controller_update;
    api.movement_clear = &bts_movement_controller_clear;
    api.volume_replace_occupied = &bts_navigation_volume_replace_occupied;
    api.ground_create = &bts_ground_navigation_create;
    api.ground_destroy = &bts_ground_navigation_destroy;
    api.ground_get_info = &bts_ground_navigation_get_info;
    api.ground_find_path = &bts_ground_navigation_find_path;
    api.ground_capture_debug = &bts_ground_navigation_capture_debug;
    api.ground_debug_destroy = &bts_ground_debug_snapshot_destroy;
    api.ground_debug_get_info = &bts_ground_debug_snapshot_get_info;
    api.ground_debug_get_tile = &bts_ground_debug_snapshot_get_tile;
    api.ground_debug_get_polygon = &bts_ground_debug_snapshot_get_polygon;
    api.ground_debug_get_link = &bts_ground_debug_snapshot_get_link;
    api.engine_create = &bts_navigation_engine_create;
    api.engine_destroy = &bts_navigation_engine_destroy;
    api.engine_add_volume = &bts_navigation_engine_add_volume;
    api.engine_build_surface = &bts_navigation_engine_build_surface;
    api.engine_build_ground = &bts_navigation_engine_build_ground;
    api.engine_remove_region = &bts_navigation_engine_remove_region;
    api.engine_agent_create = &bts_navigation_engine_agent_create;
    api.engine_agent_destroy = &bts_navigation_engine_agent_destroy;
    api.engine_navigate = &bts_navigation_engine_navigate;
    api.engine_cancel = &bts_navigation_engine_cancel;
    api.engine_update = &bts_navigation_engine_update;
    api.engine_get_status = &bts_navigation_engine_get_status;
    api.engine_get_route = &bts_navigation_engine_get_route;
    api.engine_capture_ground_debug = &bts_navigation_engine_capture_ground_debug;
    api.engine_get_ground_info = &bts_navigation_engine_get_ground_info;
    api.engine_navigate_query = &bts_navigation_engine_navigate_query;
    api.engine_build_volume = &bts_navigation_engine_build_volume;
    api.engine_connect_regions = &bts_navigation_engine_connect_regions;
    api.engine_build_ground_stream = &bts_navigation_engine_build_ground_stream;
    api.engine_synchronize_ground_stream = &bts_navigation_engine_synchronize_ground_stream;
    api.movement_get_progress = &bts_movement_controller_get_progress;
    api.engine_navigate_async = &bts_navigation_engine_navigate_async;
    api.engine_navigate_through = &bts_navigation_engine_navigate_through;
    api.engine_append_destination = &bts_navigation_engine_append_destination;
    api.engine_request_destroy = &bts_navigation_engine_request_destroy;
    api.engine_request_id = &bts_navigation_engine_request_id;
    api.engine_request_state = &bts_navigation_engine_request_state;
    api.engine_request_cancel = &bts_navigation_engine_request_cancel;
    api.engine_request_wait = &bts_navigation_engine_request_wait;
    api.engine_request_get_result = &bts_navigation_engine_request_get_result;
    api.engine_notify_changed = &bts_navigation_engine_notify_changed;
    api.engine_get_runtime_stats = &bts_navigation_engine_get_runtime_stats;
    api.engine_observe_temporary_obstacle = &bts_navigation_engine_observe_temporary_obstacle;
    api.engine_remove_temporary_obstacle = &bts_navigation_engine_remove_temporary_obstacle;
    api.engine_get_motion_plan = &bts_navigation_engine_get_motion_plan;
    api.motion_plan_destroy = &bts_motion_plan_destroy;
    api.motion_plan_get_info = &bts_motion_plan_get_info;
    api.motion_plan_sample = &bts_motion_plan_sample;
    api.motion_plan_get_path = &bts_motion_plan_get_path;
    api.motion_plan_get_diagnostics = &bts_motion_plan_get_diagnostics;
    api.motion_plan_get_segment_count = &bts_motion_plan_get_segment_count;
    api.motion_plan_get_segment = &bts_motion_plan_get_segment;
    api.motion_plan_get_departure = &bts_motion_plan_get_departure;
    api.motion_plan_get_departure_guide_point = &bts_motion_plan_get_departure_guide_point;
    api.path_get_corridor_count = &bts_navigation_path_get_corridor_count;
    api.path_capture_corridor = &bts_navigation_path_capture_corridor;
    api.corridor_destroy = &bts_navigation_corridor_destroy;
    api.corridor_get_info = &bts_navigation_corridor_get_info;
    api.corridor_copy_vertices = &bts_navigation_corridor_copy_vertices;
    api.corridor_copy_triangles = &bts_navigation_corridor_copy_triangles;
    api.corridor_copy_cells = &bts_navigation_corridor_copy_cells;

    api.engine_register_external_action = &bts_navigation_engine_register_external_action;
    api.engine_unregister_external_action = &bts_navigation_engine_unregister_external_action;
    api.engine_capture_pending_action = &bts_navigation_engine_capture_pending_action;
    api.action_destroy = &bts_navigation_action_destroy;
    api.action_get_info = &bts_navigation_action_get_info;
    api.action_copy_guide_points = &bts_navigation_action_copy_guide_points;
    api.engine_complete_action = &bts_navigation_engine_complete_action;
    api.engine_get_ground_stream_state = &bts_navigation_engine_get_ground_stream_state;
    api.engine_connect_guided_regions = &bts_navigation_engine_connect_guided_regions;
    api.engine_build_ground_lod = &bts_navigation_engine_build_ground_lod;

    api.trajectory_create_configured = &bts_navigation_trajectory_create_configured;
    api.movement_set_trajectory_configured = &bts_movement_controller_set_trajectory_configured;
    api.steering_evaluate = &bts_steering_evaluate;
    api.orca_create = &bts_orca_create;
    api.context_steering_create = &bts_context_steering_create;
    api.avoidance_destroy = &bts_avoidance_destroy;
    api.orca_add_agent = &bts_orca_add_agent;
    api.context_steering_add_agent = &bts_context_steering_add_agent;
    api.context_steering_add_obstacle = &bts_context_steering_add_obstacle;
    api.avoidance_remove_agent = &bts_avoidance_remove_agent;
    api.avoidance_get_agent_count = &bts_avoidance_get_agent_count;
    api.avoidance_set_position = &bts_avoidance_set_position;
    api.avoidance_set_preferred_velocity = &bts_avoidance_set_preferred_velocity;
    api.context_steering_set_velocity = &bts_context_steering_set_velocity;
    api.avoidance_set_shape = &bts_avoidance_set_shape;
    api.avoidance_get_agent_state = &bts_avoidance_get_agent_state;
    api.avoidance_step = &bts_avoidance_step;
    api.context_steering_set_pair = &bts_context_steering_set_pair;
    api.context_steering_clear_pair = &bts_context_steering_clear_pair;
    api.avoidance_set_intent = &bts_avoidance_set_intent;
    api.volume_inspect = &bts_navigation_volume_inspect;
    api.ground_inspect = &bts_ground_navigation_inspect;
    api.engine_inspect = &bts_navigation_engine_inspect;
    api.inspection_destroy = &bts_navigation_inspection_destroy;
    api.inspection_get_info = &bts_navigation_inspection_get_info;
    api.inspection_get_primitive = &bts_navigation_inspection_get_primitive;
    api.query_capabilities = &bts_navigation_query_capabilities;
    api.engine_query_capabilities = &bts_navigation_engine_query_capabilities;
    api.query_policy_create = &bts_navigation_query_policy_create;
    api.query_policy_destroy = &bts_navigation_query_policy_destroy;
    api.smoothing_strategy_create = &bts_smoothing_strategy_create;
    api.smoothing_strategy_destroy = &bts_smoothing_strategy_destroy;
    api.trajectory_create_custom = &bts_navigation_trajectory_create_custom;
    api.movement_set_trajectory_custom = &bts_movement_controller_set_trajectory_custom;
    const std::size_t outputSize = output_api->struct_size;
    std::memcpy(output_api, &api, std::min(outputSize, sizeof(api)));
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
