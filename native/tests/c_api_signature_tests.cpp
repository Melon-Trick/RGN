#include <beyond_the_stars/native_api.h>

#include <type_traits>

#define BTS_ASSERT_API_SIGNATURE(function, field)                                                  \
    static_assert(std::is_same_v<decltype(&(function)), decltype(BtsNativeApi::field)>,            \
                  "C ABI signature drift: " #function)

BTS_ASSERT_API_SIGNATURE(bts_native_api_version, api_version);
BTS_ASSERT_API_SIGNATURE(bts_native_get_version, get_version);
BTS_ASSERT_API_SIGNATURE(bts_native_get_last_error, get_last_error);
BTS_ASSERT_API_SIGNATURE(bts_navigation_volume_create, volume_create);
BTS_ASSERT_API_SIGNATURE(bts_navigation_volume_destroy, volume_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_volume_id, volume_id);
BTS_ASSERT_API_SIGNATURE(bts_navigation_volume_set_occupied, volume_set_occupied);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_find, path_find);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_destroy, path_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_get_count, path_get_count);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_get_point, path_get_point);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_get_info, path_get_info);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_get_corridor_count, path_get_corridor_count);
BTS_ASSERT_API_SIGNATURE(bts_navigation_path_capture_corridor, path_capture_corridor);
BTS_ASSERT_API_SIGNATURE(bts_navigation_corridor_destroy, corridor_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_corridor_get_info, corridor_get_info);
BTS_ASSERT_API_SIGNATURE(bts_navigation_corridor_copy_vertices, corridor_copy_vertices);
BTS_ASSERT_API_SIGNATURE(bts_navigation_corridor_copy_triangles, corridor_copy_triangles);
BTS_ASSERT_API_SIGNATURE(bts_navigation_corridor_copy_cells, corridor_copy_cells);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_register_external_action,
                         engine_register_external_action);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_unregister_external_action,
                         engine_unregister_external_action);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_capture_pending_action,
                         engine_capture_pending_action);
BTS_ASSERT_API_SIGNATURE(bts_navigation_action_destroy, action_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_action_get_info, action_get_info);
BTS_ASSERT_API_SIGNATURE(bts_navigation_action_copy_guide_points, action_copy_guide_points);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_complete_action, engine_complete_action);
BTS_ASSERT_API_SIGNATURE(bts_navigation_world_create, world_create);
BTS_ASSERT_API_SIGNATURE(bts_navigation_world_destroy, world_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_world_add_volume, world_add_volume);
BTS_ASSERT_API_SIGNATURE(bts_navigation_world_remove_volume, world_remove_volume);
BTS_ASSERT_API_SIGNATURE(bts_navigation_world_capture_snapshot, world_capture_snapshot);
BTS_ASSERT_API_SIGNATURE(bts_navigation_snapshot_destroy, snapshot_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_snapshot_get_info, snapshot_get_info);
BTS_ASSERT_API_SIGNATURE(bts_navigation_snapshot_find_path, snapshot_find_path);
BTS_ASSERT_API_SIGNATURE(bts_navigation_scheduler_create, scheduler_create);
BTS_ASSERT_API_SIGNATURE(bts_navigation_scheduler_destroy, scheduler_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_scheduler_submit, scheduler_submit);
BTS_ASSERT_API_SIGNATURE(bts_navigation_scheduler_get_stats, scheduler_get_stats);
BTS_ASSERT_API_SIGNATURE(bts_navigation_query_destroy, query_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_query_id, query_id);
BTS_ASSERT_API_SIGNATURE(bts_navigation_query_state, query_state);
BTS_ASSERT_API_SIGNATURE(bts_navigation_query_cancel, query_cancel);
BTS_ASSERT_API_SIGNATURE(bts_navigation_query_wait, query_wait);
BTS_ASSERT_API_SIGNATURE(bts_navigation_query_get_result, query_get_result);
BTS_ASSERT_API_SIGNATURE(bts_navigation_trajectory_create, trajectory_create);
BTS_ASSERT_API_SIGNATURE(bts_navigation_trajectory_destroy, trajectory_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_trajectory_get_info, trajectory_get_info);
BTS_ASSERT_API_SIGNATURE(bts_navigation_trajectory_sample, trajectory_sample);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_create, movement_create);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_destroy, movement_destroy);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_set_path, movement_set_path);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_set_trajectory, movement_set_trajectory);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_update, movement_update);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_clear, movement_clear);
BTS_ASSERT_API_SIGNATURE(bts_movement_controller_get_progress, movement_get_progress);
BTS_ASSERT_API_SIGNATURE(bts_navigation_volume_replace_occupied, volume_replace_occupied);
BTS_ASSERT_API_SIGNATURE(bts_ground_navigation_create, ground_create);
BTS_ASSERT_API_SIGNATURE(bts_ground_navigation_destroy, ground_destroy);
BTS_ASSERT_API_SIGNATURE(bts_ground_navigation_get_info, ground_get_info);
BTS_ASSERT_API_SIGNATURE(bts_ground_navigation_find_path, ground_find_path);
BTS_ASSERT_API_SIGNATURE(bts_ground_navigation_capture_debug, ground_capture_debug);
BTS_ASSERT_API_SIGNATURE(bts_ground_debug_snapshot_destroy, ground_debug_destroy);
BTS_ASSERT_API_SIGNATURE(bts_ground_debug_snapshot_get_info, ground_debug_get_info);
BTS_ASSERT_API_SIGNATURE(bts_ground_debug_snapshot_get_tile, ground_debug_get_tile);
BTS_ASSERT_API_SIGNATURE(bts_ground_debug_snapshot_get_polygon, ground_debug_get_polygon);
BTS_ASSERT_API_SIGNATURE(bts_ground_debug_snapshot_get_link, ground_debug_get_link);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_create, engine_create);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_destroy, engine_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_add_volume, engine_add_volume);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_build_volume, engine_build_volume);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_build_surface, engine_build_surface);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_build_ground, engine_build_ground);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_remove_region, engine_remove_region);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_connect_regions, engine_connect_regions);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_connect_guided_regions,
                         engine_connect_guided_regions);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_build_ground_stream, engine_build_ground_stream);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_build_ground_lod, engine_build_ground_lod);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_synchronize_ground_stream,
                         engine_synchronize_ground_stream);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_agent_create, engine_agent_create);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_agent_destroy, engine_agent_destroy);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_navigate, engine_navigate);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_cancel, engine_cancel);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_update, engine_update);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_get_status, engine_get_status);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_get_route, engine_get_route);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_capture_ground_debug, engine_capture_ground_debug);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_get_ground_info, engine_get_ground_info);
BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_navigate_query, engine_navigate_query);

BTS_ASSERT_API_SIGNATURE(bts_navigation_engine_get_motion_plan, engine_get_motion_plan);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_destroy, motion_plan_destroy);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_diagnostics, motion_plan_get_diagnostics);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_segment_count, motion_plan_get_segment_count);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_segment, motion_plan_get_segment);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_departure, motion_plan_get_departure);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_departure_guide_point,
                         motion_plan_get_departure_guide_point);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_info, motion_plan_get_info);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_sample, motion_plan_sample);
BTS_ASSERT_API_SIGNATURE(bts_motion_plan_get_path, motion_plan_get_path);

BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_create, surface_streaming_create);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_destroy, surface_streaming_destroy);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_register, surface_streaming_register);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_unregister, surface_streaming_unregister);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_add_invoker, surface_streaming_add_invoker);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_update_invoker, surface_streaming_update_invoker);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_remove_invoker, surface_streaming_remove_invoker);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_update, surface_streaming_update);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_clear, surface_streaming_clear);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_rebuild, surface_streaming_rebuild);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_find_path, surface_streaming_find_path);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_project, surface_streaming_project);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_tile, surface_streaming_tile);
BTS_ASSERT_API_SIGNATURE(bts_surface_streaming_stats, surface_streaming_stats);
BTS_ASSERT_API_SIGNATURE(bts_navigation_volume_capture_provider, volume_capture_provider);
BTS_ASSERT_API_SIGNATURE(bts_navigation_provider_volume_view, provider_volume_view);
BTS_ASSERT_API_SIGNATURE(bts_surface_load_complete, surface_load_complete);

int main() {}
