#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <iostream>
#include <string_view>

namespace {

void emit(std::string_view name, std::size_t value) {
    std::cout << name << '=' << value << '\n';
}

#define BTS_EMIT_SIZE(type) emit(#type ".size", sizeof(type))
#define BTS_EMIT_OFFSET(type, field) emit(#type "." #field, offsetof(type, field))

} // namespace

int main(int argumentCount, char** arguments) {
    const bool abi17 = argumentCount == 2 && std::string_view(arguments[1]) == "--abi-1.7";
    emit("pointer.size", sizeof(void*));

    BTS_EMIT_SIZE(BtsStructureHeader);
    BTS_EMIT_OFFSET(BtsStructureHeader, struct_size);
    BTS_EMIT_OFFSET(BtsStructureHeader, struct_version);
    BTS_EMIT_SIZE(BtsVec3);
    BTS_EMIT_OFFSET(BtsVec3, x);
    BTS_EMIT_OFFSET(BtsVec3, y);
    BTS_EMIT_OFFSET(BtsVec3, z);
    BTS_EMIT_SIZE(BtsInt3);
    BTS_EMIT_OFFSET(BtsInt3, x);
    BTS_EMIT_OFFSET(BtsInt3, y);
    BTS_EMIT_OFFSET(BtsInt3, z);
    BTS_EMIT_SIZE(BtsAabb);
    BTS_EMIT_OFFSET(BtsAabb, min);
    BTS_EMIT_OFFSET(BtsAabb, max);
    BTS_EMIT_SIZE(BtsTriangle);
    BTS_EMIT_OFFSET(BtsTriangle, a);
    BTS_EMIT_OFFSET(BtsTriangle, b);
    BTS_EMIT_OFFSET(BtsTriangle, c);
    BTS_EMIT_SIZE(BtsPathPoint);
    BTS_EMIT_OFFSET(BtsPathPoint, position);
    BTS_EMIT_OFFSET(BtsPathPoint, direction);
    BTS_EMIT_OFFSET(BtsPathPoint, facing_direction);
    BTS_EMIT_OFFSET(BtsPathPoint, clearance);
    BTS_EMIT_OFFSET(BtsPathPoint, recommended_speed);

    BTS_EMIT_SIZE(BtsNativeVersionInfo);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, api_major);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, api_minor);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, api_patch);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, capabilities);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, product_major);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, product_minor);
    BTS_EMIT_OFFSET(BtsNativeVersionInfo, product_patch);
    BTS_EMIT_SIZE(BtsErrorInfo);
    BTS_EMIT_OFFSET(BtsErrorInfo, status);
    BTS_EMIT_OFFSET(BtsErrorInfo, message);
    BTS_EMIT_SIZE(BtsNavigationVolumeCreateInfo);
    BTS_EMIT_OFFSET(BtsNavigationVolumeCreateInfo, bounds);
    BTS_EMIT_OFFSET(BtsNavigationVolumeCreateInfo, voxel_size);
    BTS_EMIT_OFFSET(BtsNavigationVolumeCreateInfo, maximum_voxels);
    BTS_EMIT_OFFSET(BtsNavigationVolumeCreateInfo, maximum_distance_field_voxels);
    BTS_EMIT_OFFSET(BtsNavigationVolumeCreateInfo, maximum_propagated_distance);
    BTS_EMIT_SIZE(BtsNavigationAgentProfile);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, domains);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, domain_count);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, actions);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, action_count);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, radius);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, height);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, maximum_speed);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, maximum_acceleration);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, maximum_deceleration);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, maximum_jerk);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, maximum_turn_rate_radians);
    BTS_EMIT_OFFSET(BtsNavigationAgentProfile, move_only_in_facing_direction);
    emit("BtsNavigationPathQuery.size",
         abi17 ? offsetof(BtsNavigationPathQuery, heuristic) : sizeof(BtsNavigationPathQuery));
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, start);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, goal);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, agent_radius);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, algorithm);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, maximum_expanded_nodes);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, preferred_clearance);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, clearance_weight);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, maximum_inter_volume_gap);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, allow_partial);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, smoothing_subdivisions);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, initial_direction);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, minimum_turning_radius);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, maximum_turn_radians_per_step);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, maximum_pitch_radians);
    BTS_EMIT_OFFSET(BtsNavigationPathQuery, allow_reverse);
    if (!abi17) {
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, heuristic);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, connectivity);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, heuristic_weight);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, fixed_traversal_cost);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, shortcut_path);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, post_process_cost_tolerance);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, corridor_sample_spacing);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, trajectory_maximum_speed);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, trajectory_maximum_lateral_acceleration);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, hierarchy_enabled);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, hierarchy_minimum_distance_voxels);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, hierarchy_maximum_expanded_nodes);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, vertical_movement_cost_multiplier);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, reverse_cost_multiplier);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, require_goal_direction);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, goal_direction);
        BTS_EMIT_OFFSET(BtsNavigationPathQuery, goal_direction_tolerance_radians);
    }
    BTS_EMIT_SIZE(BtsNavigationPathPointInfo);
    BTS_EMIT_OFFSET(BtsNavigationPathPointInfo, point);
    BTS_EMIT_SIZE(BtsNavigationPathInfo);
    BTS_EMIT_OFFSET(BtsNavigationPathInfo, point_count);
    BTS_EMIT_OFFSET(BtsNavigationPathInfo, cost);
    BTS_EMIT_OFFSET(BtsNavigationPathInfo, length);
    BTS_EMIT_OFFSET(BtsNavigationPathInfo, minimum_clearance);
    BTS_EMIT_OFFSET(BtsNavigationPathInfo, expanded_nodes);
    BTS_EMIT_OFFSET(BtsNavigationPathInfo, line_of_sight_checks);
    BTS_EMIT_SIZE(BtsNavigationWorldCreateInfo);
    BTS_EMIT_SIZE(BtsNavigationSnapshotInfo);
    BTS_EMIT_OFFSET(BtsNavigationSnapshotInfo, generation);
    BTS_EMIT_OFFSET(BtsNavigationSnapshotInfo, volume_count);
    BTS_EMIT_SIZE(BtsNavigationSchedulerCreateInfo);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerCreateInfo, worker_count);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerCreateInfo, maximum_queued_queries);
    BTS_EMIT_SIZE(BtsNavigationSchedulerStats);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, queued);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, running);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, submitted);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, completed);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, cancelled);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, timed_out);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, rejected);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, queue_high_watermark);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, total_queue_wait_nanoseconds);
    BTS_EMIT_OFFSET(BtsNavigationSchedulerStats, total_execution_nanoseconds);
    emit("BtsNavigationAsyncQuery.size", abi17 ? 128U : sizeof(BtsNavigationAsyncQuery));
    BTS_EMIT_OFFSET(BtsNavigationAsyncQuery, path);
    if (abi17) {
        emit("BtsNavigationAsyncQuery.priority", 104U);
        emit("BtsNavigationAsyncQuery.maximum_queue_wait_milliseconds", 112U);
        emit("BtsNavigationAsyncQuery.maximum_runtime_milliseconds", 120U);
    } else {
        BTS_EMIT_OFFSET(BtsNavigationAsyncQuery, priority);
        BTS_EMIT_OFFSET(BtsNavigationAsyncQuery, maximum_queue_wait_milliseconds);
        BTS_EMIT_OFFSET(BtsNavigationAsyncQuery, maximum_runtime_milliseconds);
    }
    BTS_EMIT_SIZE(BtsNavigationTrajectorySettings);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySettings, agent_radius);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySettings, tangent_scale);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySettings, maximum_chord_length);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySettings, maximum_curve_deviation);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySettings, maximum_samples);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySettings, maximum_repair_iterations);
    BTS_EMIT_SIZE(BtsNavigationTrajectoryInfo);
    BTS_EMIT_OFFSET(BtsNavigationTrajectoryInfo, length);
    BTS_EMIT_OFFSET(BtsNavigationTrajectoryInfo, segment_count);
    BTS_EMIT_OFFSET(BtsNavigationTrajectoryInfo, sample_count);
    BTS_EMIT_OFFSET(BtsNavigationTrajectoryInfo, volume_revision);
    BTS_EMIT_SIZE(BtsNavigationTrajectorySample);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, position);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, tangent);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, facing);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, distance);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, normalized_distance);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, curvature);
    BTS_EMIT_OFFSET(BtsNavigationTrajectorySample, segment);
    emit("BtsMovementControllerSettings.size",
         abi17 ? offsetof(BtsMovementControllerSettings, minimum_progress_distance)
               : sizeof(BtsMovementControllerSettings));
    BTS_EMIT_OFFSET(BtsMovementControllerSettings, waypoint_tolerance);
    BTS_EMIT_OFFSET(BtsMovementControllerSettings, look_ahead_distance);
    BTS_EMIT_OFFSET(BtsMovementControllerSettings, slowdown_distance);
    if (!abi17) {
        BTS_EMIT_OFFSET(BtsMovementControllerSettings, minimum_progress_distance);
        BTS_EMIT_OFFSET(BtsMovementControllerSettings, stall_timeout_seconds);
        BTS_EMIT_OFFSET(BtsMovementControllerSettings, maximum_progress_sample_seconds);
        BTS_EMIT_SIZE(BtsMovementProgress);
        BTS_EMIT_OFFSET(BtsMovementProgress, path_point_index);
        BTS_EMIT_OFFSET(BtsMovementProgress, seconds_without_progress);
        BTS_EMIT_OFFSET(BtsMovementProgress, reference_remaining_distance);
        BTS_EMIT_OFFSET(BtsMovementProgress, status);
    }
    BTS_EMIT_SIZE(BtsMovementState);
    BTS_EMIT_OFFSET(BtsMovementState, position);
    BTS_EMIT_OFFSET(BtsMovementState, velocity);
    BTS_EMIT_OFFSET(BtsMovementState, acceleration);
    BTS_EMIT_OFFSET(BtsMovementState, forward);
    BTS_EMIT_OFFSET(BtsMovementState, up);
    BTS_EMIT_SIZE(BtsMovementCommand);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_direction);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_velocity);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_acceleration);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_jerk);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_forward);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_up);
    BTS_EMIT_OFFSET(BtsMovementCommand, target);
    BTS_EMIT_OFFSET(BtsMovementCommand, desired_speed);
    BTS_EMIT_OFFSET(BtsMovementCommand, remaining_distance);
    BTS_EMIT_OFFSET(BtsMovementCommand, path_point_index);
    BTS_EMIT_OFFSET(BtsMovementCommand, reached_path_end);
    BTS_EMIT_OFFSET(BtsMovementCommand, valid);
    emit("BtsGroundNavigationSettings.size",
         abi17 ? offsetof(BtsGroundNavigationSettings, candidate_link_oversampling)
               : sizeof(BtsGroundNavigationSettings));
    BTS_EMIT_OFFSET(BtsGroundNavigationSettings, cell_size);
    BTS_EMIT_OFFSET(BtsGroundNavigationSettings, maximum_straight_path_points);
    BTS_EMIT_OFFSET(BtsGroundNavigationSettings, maximum_jump_rise);
    BTS_EMIT_OFFSET(BtsGroundNavigationSettings, maximum_generated_links);
    BTS_EMIT_OFFSET(BtsGroundNavigationSettings, maximum_fall_distance);
    if (!abi17) {
        BTS_EMIT_OFFSET(BtsGroundNavigationSettings, candidate_link_oversampling);
        BTS_EMIT_OFFSET(BtsGroundNavigationSettings, maximum_candidate_links);
        BTS_EMIT_OFFSET(BtsGroundNavigationSettings, maximum_rejected_link_diagnostics);
        BTS_EMIT_OFFSET(BtsGroundNavigationSettings, region_partitioning);
        BTS_EMIT_SIZE(BtsGroundStreamingSettings);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, tile_size);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, maximum_tiles);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, asynchronous_refinement);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, minimum_agent_radius);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, maximum_agent_radius);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, traversal_cost_scale);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, detail_level);
        BTS_EMIT_OFFSET(BtsGroundStreamingSettings, maximum_cached_paths);
        BTS_EMIT_SIZE(BtsGroundStreamingUpdate);
        BTS_EMIT_OFFSET(BtsGroundStreamingUpdate, revision);
        BTS_EMIT_OFFSET(BtsGroundStreamingUpdate, total_nanoseconds);
    }
    emit("BtsGroundNavigationInfo.size", abi17 ? 80U : sizeof(BtsGroundNavigationInfo));
    if (!abi17) {
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, geometry_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, rasterization_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, regions_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, contours_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, polygon_mesh_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, detail_mesh_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, links_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, navigation_data_nanoseconds);
        BTS_EMIT_OFFSET(BtsGroundNavigationInfo, total_nanoseconds);
    }
    BTS_EMIT_OFFSET(BtsGroundNavigationInfo, bounds);
    BTS_EMIT_OFFSET(BtsGroundNavigationInfo, width);
    BTS_EMIT_OFFSET(BtsGroundNavigationInfo, polygon_count);
    BTS_EMIT_OFFSET(BtsGroundNavigationInfo, generated_link_count);
    BTS_EMIT_SIZE(BtsGroundDebugSnapshotInfo);
    BTS_EMIT_OFFSET(BtsGroundDebugSnapshotInfo, query_state);
    if (!abi17)
        BTS_EMIT_OFFSET(BtsGroundDebugSnapshotInfo, extraction_failure);
    BTS_EMIT_OFFSET(BtsGroundDebugSnapshotInfo, query_start);
    BTS_EMIT_OFFSET(BtsGroundDebugSnapshotInfo, tile_count);
    BTS_EMIT_OFFSET(BtsGroundDebugSnapshotInfo, corridor_polygon_count);
    BTS_EMIT_SIZE(BtsGroundDebugTile);
    BTS_EMIT_OFFSET(BtsGroundDebugTile, bounds);
    BTS_EMIT_OFFSET(BtsGroundDebugTile, first_polygon);
    BTS_EMIT_SIZE(BtsGroundDebugPolygon);
    BTS_EMIT_OFFSET(BtsGroundDebugPolygon, vertices);
    BTS_EMIT_OFFSET(BtsGroundDebugPolygon, reference);
    BTS_EMIT_OFFSET(BtsGroundDebugPolygon, flags);
    BTS_EMIT_SIZE(BtsGroundDebugLink);
    BTS_EMIT_OFFSET(BtsGroundDebugLink, start);
    BTS_EMIT_OFFSET(BtsGroundDebugLink, radius);
    BTS_EMIT_OFFSET(BtsGroundDebugLink, flags);

    if (!abi17) {
        BTS_EMIT_SIZE(BtsNavigationEngineHandle);
        BTS_EMIT_OFFSET(BtsNavigationEngineHandle, index);
        BTS_EMIT_OFFSET(BtsNavigationEngineHandle, generation);
        BTS_EMIT_SIZE(BtsNavigationEngineCreateInfo);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, maximum_diagnostic_records);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, worker_count);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, maximum_queued_jobs);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, maximum_cached_paths);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, maximum_cached_path_bytes);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, local_rebuild_priority);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, near_agent_priority_boost);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, near_agent_distance);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, stationary_obstacle_speed);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, stationary_obstacle_seconds);
        BTS_EMIT_OFFSET(BtsNavigationEngineCreateInfo, temporary_obstacle_padding);
        BTS_EMIT_SIZE(BtsSurfaceNavigationSettings);
        BTS_EMIT_OFFSET(BtsSurfaceNavigationSettings, maximum_projection_distance);
        BTS_EMIT_OFFSET(BtsSurfaceNavigationSettings, maximum_triangles);
        BTS_EMIT_OFFSET(BtsSurfaceNavigationSettings, maximum_edges);
        BTS_EMIT_SIZE(BtsNavigationEngineRegionInfo);
        BTS_EMIT_OFFSET(BtsNavigationEngineRegionInfo, handle);
        BTS_EMIT_OFFSET(BtsNavigationEngineRegionInfo, domain);
        BTS_EMIT_OFFSET(BtsNavigationEngineRegionInfo, bounds);
        BTS_EMIT_SIZE(BtsNavigationConnection);
        BTS_EMIT_OFFSET(BtsNavigationConnection, from_region);
        BTS_EMIT_OFFSET(BtsNavigationConnection, to_region);
        BTS_EMIT_OFFSET(BtsNavigationConnection, entry);
        BTS_EMIT_OFFSET(BtsNavigationConnection, exit);
        BTS_EMIT_OFFSET(BtsNavigationConnection, action);
        BTS_EMIT_OFFSET(BtsNavigationConnection, user_data);
        BTS_EMIT_OFFSET(BtsNavigationConnection, traversal_cost);
        BTS_EMIT_OFFSET(BtsNavigationConnection, bidirectional);
        BTS_EMIT_OFFSET(BtsNavigationConnection, enabled);
        BTS_EMIT_OFFSET(BtsNavigationConnection, motion);
        BTS_EMIT_OFFSET(BtsNavigationConnection, entry_direction);
        BTS_EMIT_OFFSET(BtsNavigationConnection, exit_direction);
        BTS_EMIT_OFFSET(BtsNavigationConnection, direction_tolerance_radians);
        BTS_EMIT_OFFSET(BtsNavigationConnection, minimum_speed);
        BTS_EMIT_OFFSET(BtsNavigationConnection, maximum_speed);
        BTS_EMIT_OFFSET(BtsNavigationConnection, duration);
        BTS_EMIT_OFFSET(BtsNavigationConnection, gravity);
        BTS_EMIT_OFFSET(BtsNavigationConnection, guide_points);
        BTS_EMIT_OFFSET(BtsNavigationConnection, guide_point_count);
        BTS_EMIT_SIZE(BtsNavigationEngineStartInfo);
        BTS_EMIT_OFFSET(BtsNavigationEngineStartInfo, request_id);
        BTS_EMIT_OFFSET(BtsNavigationEngineStartInfo, path_status);
        BTS_EMIT_SIZE(BtsNavigationEngineFrame);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, agent);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, request_id);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, state);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, path_status);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, movement);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, destination);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, segment_index);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, segment_count);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, has_transition);
        BTS_EMIT_OFFSET(BtsNavigationEngineFrame, progress);
        BTS_EMIT_SIZE(BtsNavigationEngineRuntimeStats);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, queued_jobs);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, running_jobs);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, submitted_jobs);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, completed_jobs);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cancelled_jobs);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, automatic_repaths);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, local_invalidations);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cached_paths);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cache_retained_bytes);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cache_hits);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cache_misses);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cache_evictions);
        BTS_EMIT_OFFSET(BtsNavigationEngineRuntimeStats, cache_invalidations);
        BTS_EMIT_SIZE(BtsNavigationTemporaryObstacleObservation);
        BTS_EMIT_OFFSET(BtsNavigationTemporaryObstacleObservation, id);
        BTS_EMIT_OFFSET(BtsNavigationTemporaryObstacleObservation, bounds);
        BTS_EMIT_OFFSET(BtsNavigationTemporaryObstacleObservation, speed);
        BTS_EMIT_OFFSET(BtsNavigationTemporaryObstacleObservation, delta_seconds);
        BTS_EMIT_OFFSET(BtsNavigationTemporaryObstacleObservation, enabled);
    }

    emit("BtsNativeApi.size", abi17 ? offsetof(BtsNativeApi, engine_create) : sizeof(BtsNativeApi));
    BTS_EMIT_OFFSET(BtsNativeApi, abi_major);
    BTS_EMIT_OFFSET(BtsNativeApi, abi_minor);
    BTS_EMIT_OFFSET(BtsNativeApi, api_version);
    BTS_EMIT_OFFSET(BtsNativeApi, get_version);
    BTS_EMIT_OFFSET(BtsNativeApi, get_last_error);
    BTS_EMIT_OFFSET(BtsNativeApi, volume_create);
    BTS_EMIT_OFFSET(BtsNativeApi, volume_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, volume_id);
    BTS_EMIT_OFFSET(BtsNativeApi, volume_set_occupied);
    BTS_EMIT_OFFSET(BtsNativeApi, path_find);
    BTS_EMIT_OFFSET(BtsNativeApi, path_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, path_get_count);
    BTS_EMIT_OFFSET(BtsNativeApi, path_get_point);
    BTS_EMIT_OFFSET(BtsNativeApi, path_get_info);
    BTS_EMIT_OFFSET(BtsNativeApi, world_create);
    BTS_EMIT_OFFSET(BtsNativeApi, world_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, world_add_volume);
    BTS_EMIT_OFFSET(BtsNativeApi, world_remove_volume);
    BTS_EMIT_OFFSET(BtsNativeApi, world_capture_snapshot);
    BTS_EMIT_OFFSET(BtsNativeApi, snapshot_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, snapshot_get_info);
    BTS_EMIT_OFFSET(BtsNativeApi, snapshot_find_path);
    BTS_EMIT_OFFSET(BtsNativeApi, scheduler_create);
    BTS_EMIT_OFFSET(BtsNativeApi, scheduler_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, scheduler_submit);
    BTS_EMIT_OFFSET(BtsNativeApi, scheduler_get_stats);
    BTS_EMIT_OFFSET(BtsNativeApi, query_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, query_id);
    BTS_EMIT_OFFSET(BtsNativeApi, query_state);
    BTS_EMIT_OFFSET(BtsNativeApi, query_cancel);
    BTS_EMIT_OFFSET(BtsNativeApi, query_wait);
    BTS_EMIT_OFFSET(BtsNativeApi, query_get_result);
    BTS_EMIT_OFFSET(BtsNativeApi, trajectory_create);
    BTS_EMIT_OFFSET(BtsNativeApi, trajectory_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, trajectory_get_info);
    BTS_EMIT_OFFSET(BtsNativeApi, trajectory_sample);
    BTS_EMIT_OFFSET(BtsNativeApi, movement_create);
    BTS_EMIT_OFFSET(BtsNativeApi, movement_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, movement_set_path);
    BTS_EMIT_OFFSET(BtsNativeApi, movement_set_trajectory);
    BTS_EMIT_OFFSET(BtsNativeApi, movement_update);
    BTS_EMIT_OFFSET(BtsNativeApi, movement_clear);
    BTS_EMIT_OFFSET(BtsNativeApi, volume_replace_occupied);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_create);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_get_info);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_find_path);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_capture_debug);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_debug_destroy);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_debug_get_info);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_debug_get_tile);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_debug_get_polygon);
    BTS_EMIT_OFFSET(BtsNativeApi, ground_debug_get_link);
    if (!abi17) {
        BTS_EMIT_OFFSET(BtsNativeApi, engine_create);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_destroy);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_add_volume);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_build_surface);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_build_ground);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_remove_region);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_agent_create);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_agent_destroy);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_navigate);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_cancel);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_update);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_get_status);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_get_route);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_capture_ground_debug);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_get_ground_info);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_navigate_query);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_build_volume);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_connect_regions);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_build_ground_stream);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_synchronize_ground_stream);
        BTS_EMIT_OFFSET(BtsNativeApi, movement_get_progress);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_navigate_async);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_navigate_through);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_append_destination);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_request_destroy);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_request_id);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_request_state);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_request_cancel);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_request_wait);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_request_get_result);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_notify_changed);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_get_runtime_stats);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_observe_temporary_obstacle);
        BTS_EMIT_OFFSET(BtsNativeApi, engine_remove_temporary_obstacle);
    }
}
