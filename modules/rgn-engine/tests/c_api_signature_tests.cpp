#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>

// Golden persisted values: a source/package rename must never change saved capabilities.
static_assert(rgn::navigation_domains::ground.value() == UINT64_C(1078695491815567197));
static_assert(rgn::navigation_domains::volume.value() == UINT64_C(7321773233912512452));
static_assert(rgn::navigation_domains::surface.value() == UINT64_C(11626159027743021041));
static_assert(rgn::navigation_actions::jump.value() == UINT64_C(4334361179619447834));
static_assert(rgn::navigation_actions::guided.value() == UINT64_C(16612555437960261986));
static_assert(rgn::navigation_actions::groundLink.value() == UINT64_C(5563679953730385344));

#include <cstdint>
#include <type_traits>

#define RGN_ASSERT_API_SIGNATURE(function, field)                                                  \
    static_assert(std::is_same_v<decltype(&(function)), decltype(RgnNativeApi::field)>,            \
                  "C ABI signature drift: " #function)

RGN_ASSERT_API_SIGNATURE(rgn_driven_step_with_receipt, driven_step_with_receipt);
RGN_ASSERT_API_SIGNATURE(rgn_driven_reserved_step_with_receipt, driven_reserved_step_with_receipt);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_driven_step_with_receipt,
                         engine_driven_step_with_receipt);
RGN_ASSERT_API_SIGNATURE(rgn_native_api_version, api_version);
RGN_ASSERT_API_SIGNATURE(rgn_native_get_version, get_version);
RGN_ASSERT_API_SIGNATURE(rgn_native_get_last_error, get_last_error);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_volume_create, volume_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_volume_destroy, volume_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_volume_id, volume_id);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_volume_set_occupied, volume_set_occupied);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_find, path_find);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_destroy, path_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_get_count, path_get_count);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_get_point, path_get_point);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_get_info, path_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_get_corridor_count, path_get_corridor_count);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_path_capture_corridor, path_capture_corridor);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_corridor_destroy, corridor_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_corridor_get_info, corridor_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_corridor_copy_vertices, corridor_copy_vertices);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_corridor_copy_triangles, corridor_copy_triangles);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_corridor_copy_cells, corridor_copy_cells);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_register_external_action,
                         engine_register_external_action);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_unregister_external_action,
                         engine_unregister_external_action);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_capture_pending_action,
                         engine_capture_pending_action);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_action_destroy, action_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_action_get_info, action_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_action_copy_guide_points, action_copy_guide_points);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_complete_action, engine_complete_action);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_world_create, world_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_world_destroy, world_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_world_add_volume, world_add_volume);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_world_remove_volume, world_remove_volume);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_world_capture_snapshot, world_capture_snapshot);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_snapshot_destroy, snapshot_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_snapshot_get_info, snapshot_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_snapshot_find_path, snapshot_find_path);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_scheduler_create, scheduler_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_scheduler_destroy, scheduler_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_scheduler_submit, scheduler_submit);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_scheduler_get_stats, scheduler_get_stats);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_query_destroy, query_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_query_id, query_id);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_query_state, query_state);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_query_cancel, query_cancel);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_query_wait, query_wait);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_query_get_result, query_get_result);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_trajectory_create, trajectory_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_trajectory_destroy, trajectory_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_trajectory_get_info, trajectory_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_trajectory_sample, trajectory_sample);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_create, movement_create);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_destroy, movement_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_set_path, movement_set_path);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_set_trajectory, movement_set_trajectory);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_update, movement_update);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_clear, movement_clear);
RGN_ASSERT_API_SIGNATURE(rgn_movement_controller_get_progress, movement_get_progress);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_volume_replace_occupied, volume_replace_occupied);
RGN_ASSERT_API_SIGNATURE(rgn_ground_navigation_create, ground_create);
RGN_ASSERT_API_SIGNATURE(rgn_ground_navigation_destroy, ground_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_ground_navigation_get_info, ground_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_ground_navigation_find_path, ground_find_path);
RGN_ASSERT_API_SIGNATURE(rgn_ground_navigation_capture_debug, ground_capture_debug);
RGN_ASSERT_API_SIGNATURE(rgn_ground_debug_snapshot_destroy, ground_debug_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_ground_debug_snapshot_get_info, ground_debug_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_ground_debug_snapshot_get_tile, ground_debug_get_tile);
RGN_ASSERT_API_SIGNATURE(rgn_ground_debug_snapshot_get_polygon, ground_debug_get_polygon);
RGN_ASSERT_API_SIGNATURE(rgn_ground_debug_snapshot_get_link, ground_debug_get_link);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_create, engine_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_destroy, engine_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_add_volume, engine_add_volume);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_build_volume, engine_build_volume);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_build_surface, engine_build_surface);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_build_ground, engine_build_ground);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_remove_region, engine_remove_region);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_connect_regions, engine_connect_regions);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_connect_guided_regions,
                         engine_connect_guided_regions);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_build_ground_stream, engine_build_ground_stream);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_build_ground_lod, engine_build_ground_lod);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_synchronize_ground_stream,
                         engine_synchronize_ground_stream);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_agent_create, engine_agent_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_agent_destroy, engine_agent_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_navigate, engine_navigate);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_cancel, engine_cancel);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_update, engine_update);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_get_status, engine_get_status);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_get_route, engine_get_route);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_capture_ground_debug, engine_capture_ground_debug);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_get_ground_info, engine_get_ground_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_navigate_query, engine_navigate_query);

RGN_ASSERT_API_SIGNATURE(rgn_navigation_engine_get_motion_plan, engine_get_motion_plan);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_destroy, motion_plan_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_diagnostics, motion_plan_get_diagnostics);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_segment_count, motion_plan_get_segment_count);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_segment, motion_plan_get_segment);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_departure, motion_plan_get_departure);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_departure_guide_point,
                         motion_plan_get_departure_guide_point);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_info, motion_plan_get_info);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_sample, motion_plan_sample);
RGN_ASSERT_API_SIGNATURE(rgn_motion_plan_get_path, motion_plan_get_path);

RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_create, surface_streaming_create);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_destroy, surface_streaming_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_register, surface_streaming_register);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_unregister, surface_streaming_unregister);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_add_invoker, surface_streaming_add_invoker);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_update_invoker, surface_streaming_update_invoker);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_remove_invoker, surface_streaming_remove_invoker);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_update, surface_streaming_update);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_clear, surface_streaming_clear);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_rebuild, surface_streaming_rebuild);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_find_path, surface_streaming_find_path);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_project, surface_streaming_project);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_tile, surface_streaming_tile);
RGN_ASSERT_API_SIGNATURE(rgn_surface_streaming_stats, surface_streaming_stats);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_create, resolution_create);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_destroy, resolution_destroy);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_build, resolution_build);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_find_path, resolution_find_path);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_clear, resolution_clear);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_info, resolution_info);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_region, resolution_region);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_provider, resolution_provider);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_resolution_provider_at, resolution_provider_at);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_volume_capture_provider, volume_capture_provider);
RGN_ASSERT_API_SIGNATURE(rgn_navigation_provider_volume_view, provider_volume_view);
RGN_ASSERT_API_SIGNATURE(rgn_surface_load_complete, surface_load_complete);

int main() {}
