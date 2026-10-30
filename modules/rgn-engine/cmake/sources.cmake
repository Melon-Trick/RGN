include_guard(GLOBAL)

# Headers are registered as target sources so IDEs such as CLion can associate
# every file with the native target. CONFIGURE_DEPENDS keeps this IDE manifest
# current when a header is added without using a glob for compiled sources.
file(GLOB_RECURSE RGN_NATIVE_PUBLIC_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
file(GLOB_RECURSE RGN_NATIVE_INTERNAL_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/internal/*.h")
set(RGN_NATIVE_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/vector_conversion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/path_conversion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/query_conversion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_volume.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_paths.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/framework/transport/error_boundary.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_coordination.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_cbs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/planning/native_api_compute.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_catalog.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_arrival_layout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_arrival_placement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_rested_arrivals.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_stationary_ground.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_stationary_cohort.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_reservation_route_candidates.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_reservation_arrival_candidates.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/arrival/controller.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/stationary_ground.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/stationary_corners.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/stationary_gaps.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/stationary_endpoints.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_reservation_recovery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/planning/native_api_incremental.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/topology/native_api_domain_routes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/topology/native_api_provider_routes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_mapf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/formations/native_api_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/formations/native_api_moving_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/framework/execution/native_api_execution_control.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_traffic_forecasts.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_reserved_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/navigation_incremental_routes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/search_policies.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/strategies/reverse_lpa.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/strategies/d_star_lite.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/strategies/batch_bellman_ford.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/batch_field.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/compute/backend_registry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/compute/cpu_field.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/compute_capabilities.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/compute/vulkan_field.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/compute/vulkan_unavailable.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/incremental/navigation_provider_routes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/navigation_congestion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/navigation_reservations.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/grid_arrival_layout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/navigation_arrival_placement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/navigation_rested_arrivals.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/grid_arrival_placement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/perimeter_arrival_layout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/minimum_cost_perimeter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/arrival/navigation_arrival_layout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/reservation_batch_scheduler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/serial_cohort.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_cbs_reservations.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/cbs/budget/fixed.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/cbs/budget/time_memory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/cbs/budget/composition.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_cbs_publication.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_reservation_forecast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_reservation_candidate.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_reservation_catalog.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_reservation_spatial_candidates.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_reservation_occupancy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_reservation_admission.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/navigation_mapf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/mapf_pair_search.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/mapf_conflict_search.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/navigation_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_moving_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_modes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_rigid.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_adaptive.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_continuous.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_assembly.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_continuous_geometry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_execution_certification.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_batches.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_candidates.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_certification.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_direct.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_excursion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lanes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_parameter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_layout_envelope.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_layout_support.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_layers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lifted_transverse.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lifted_longitudinal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lifted_direct.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lowered_transverse.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lowered_longitudinal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_deformation_lowered_direct.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_separation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_terminal_restoration.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_stopped.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/formation/moving_execution_modes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_moving_formation_step.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_moving_formation_admission.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_moving_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/navigation_trajectory_sampling.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/curve_prefix_capture.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/alternatives.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_moving_formation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_reserved_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/layout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/layout_algorithms.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/line.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/column.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/grid.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/wedge.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/coordination/formation/circle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_path_batch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/abi/native_api_version.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/agents/native_api_movement_policy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/abi/native_api_dispatch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/abi/native_api_provider_dispatch.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_engine.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_engine_runtime.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_engine_regions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_engine_links.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/ground/native_api_ground.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_inspection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_query_capabilities.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_query_policy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_observer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_events.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_path_data.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/streaming/native_api_streaming.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/streaming/native_api_surface_streaming.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/streaming/native_api_resolution.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_modifiers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_occlusion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_provider_services.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/agents/native_api_replan.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_semantic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_spatial.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_post_process.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_tactical.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/agents/native_api_tracker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/agents/native_api_navigator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_raycast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/native_api_chunk.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/persistence/native_api_archive.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/topology/native_api_connectivity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/persistence/native_api_archive_io.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_smoothing_strategy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_motion_model.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/agents/native_api_driven_motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_engine_driven.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/actions/native_api_action_trajectory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_schedule_shared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/actions/native_api_action_trajectory_custom.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_provider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/queries/native_api_planner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_movement_preparation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_movement_continuation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/avoidance/native_api_steering.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/avoidance/native_api_avoidance.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/avoidance/native_api_avoidance_intents.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/avoidance/native_api_prepared_avoidance_intents.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_motion_plan.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/actions/native_api_actions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/motion/native_api_playback.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/coordination/native_api_prepared_reservations.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/world/topology/native_api_corridor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ffi/engine/native_api_runtime.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/events/navigation_event_stream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/geometry/triangle_soup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/geometry/trajectory_constraint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/clearance/distance_propagation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/clearance/volume_clearance_field.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/hierarchy/volume_hierarchy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/volume/volume.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/volume/volume_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/volume/volume_build_region.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/streaming/navigation_chunk.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/streaming/navigation_chunk_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/streaming/navigation_chunk_incremental_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/world/navigation_dynamic_occlusion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/world/navigation_reference_frame_system.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/navigation_resolution_system.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/surface_navigation_runtime.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/volume/volume_build_settings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/foundation/navigation_types.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/framework/memory/retained_memory_budget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/framework/math/timed_linear_separation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/framework/math/binary32_affine_rounding.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/framework/math/binary32_plane_intersection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/foundation/navigation_shape.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/foundation/navigation_transform.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/spatial/spatial_math.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/volume/volume_mutation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/persistence/volume_archive_codec.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/query/volume_reachability.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/query/navigation_spatial_query.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/query/volume_traversal_query.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/geometry/triangle_box_intersection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/topology/volume_region_matrix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/topology/navigation_connectivity_graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/agent/agent_profile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/routing/agent_route_planner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/routing/agent_route_policy_compiler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/navigation_action_system.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/navigation_action_snapshot.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/navigation_action_trajectory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/action_trajectory_ballistic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/action_trajectory_guided.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/movement_controller.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/movement_lifecycle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/movement_prediction.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/prediction/algorithms.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/prediction/tracking.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/prediction/braking_prefix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_motion_schedule.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/preparation/movement_preparation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/preparation_support.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/stationary_controller.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/serial_preparation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/cohort_certificate.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/cohort_capture.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/guidance/cohort_preparation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/schedule/controller_capture.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/navigation_action_schedule.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/actions/navigation_reserved_action.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_driven_motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_driven_schedule.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_reserved_driven_movement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_traffic_arbitration.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_reserved_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_reservation_recovery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_prepared_reservations.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/navigation_reserved_movement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/control/reservation/continuation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/models/navigation_motion_model.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/models/built_in/ground_vehicle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/models/built_in/six_dof.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/models/navigation_motion_driver.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/constraints/velocity_projection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/constraints/velocity_projection_dykstra.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/constraints/velocity_projection_pairs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/diagnostics/navigation_diagnostics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/world/navigation_modifier_system.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/agents/navigation_navigator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_snapshot.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_execution.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/action_step.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/step_context.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/movement_step.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/movement_command.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/movement_departure.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/action_proposal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/execution/action_completion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_driven_actions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_driven_schedule.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_reservations.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_reservation_replan.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_reserved_traffic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_reservations.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/session/navigation_service_planning.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/agents/navigator_query_pipeline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/agents/navigator_state_machine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/scheduling/navigation_query_scheduler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/scheduling/query/navigation_query_control_block.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/scheduling/query/navigation_query_executor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/scheduling/query/navigation_query_handle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/scheduling/query/navigation_query_metrics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/scheduling/query/navigation_query_queue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/chunk_world_assembler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/world/navigation_snapshot.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/navigation_streaming_system.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/persistence/navigation_world_archive.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/world/volume_registry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/world/world_state.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/providers/volume_navigation_provider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/providers/volume_routing_graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/providers/volume_routing_edges.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/i_navigation_provider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/navigation_transition_generator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/providers/navigation_kinematic_link_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/routing/navigation_kinematic_link_generator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/multi_domain_planner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/multi_domain_graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/multi_domain_path_assembler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/multi_domain_portal_refinement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/multi_domain_route_search.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/bidirectional_route_search.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/route_search_support.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/retained_route_search.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/multi_domain/multi_domain_store.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/navigation_path.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/navigation_domain_route.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/navigation_domain_transition.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/query_options.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/path_query_engine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/volume_corridor_capture.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/path_composer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/query_waypoint_route.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/navigation_corridor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/core/navigation_planner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/queries/navigation_path_batch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/queries/navigation_reachability_query.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/dynamic/navigation_dynamic_replanner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/following/navigation_path_follower.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/following/trajectory_tracking.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/following/navigation_progress_monitor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/path_query.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/hierarchy_corridor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/search_cost.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/search_context.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/path_reconstruction.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/kinematic_state.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/kinematic_motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/kinematic_search_context.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/kinematic_path_reconstruction.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/search_strategy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/dijkstra.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_a_star.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_theta_star.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_lazy_theta_star.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_kinematic_a_star.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_path_heuristic_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_path_traversal_cost_calculator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/search/navigation_query_filter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/navigation_path_post_processor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/path_annotation_stages.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/path_optimization_stages.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/strategies/uniform_catmull_rom.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/strategies/shortcut.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/path_optimization_strategies.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/post_processing/path_segment_evaluator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/raycasting/navigation_raycaster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/raycasting/navigation_multi_chunk_raycaster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/world/raycasting/navigation_multi_chunk_cone_caster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/semantic/navigation_semantic.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_geometry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_graph_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_navigation_provider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_pathfinder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_route_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_route_cost.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_route_materialization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/surface/surface_routing_graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/tactical/navigation_tactical_data_converter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/planning/tactical/navigation_tactical_reasoning.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/ground_trajectory_constraint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/motion_plan.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/motion_route_layout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/navigation_trajectory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/fitting/attempt.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/fitting/pipeline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/smoothing.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/curves/catmull_rom.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/curves/hermite.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/curves/natural_spline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/curves/polyline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/optimizers/coordinate_search.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/optimizers/gradient_descent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/optimizers/knot_objective.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/smoothing_algorithms.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/curve_tangents.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/steering_intent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/stop.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/seek.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/arrive.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/flee.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/pursue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/evade.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/match_velocity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/algorithms/orbit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/intent/steering_algorithms.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/trajectory/navigation_trajectory_tracker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_setup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/region_publication.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_ground.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_agents.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_playback.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_playback_schedule.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_requests.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_runtime.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_scheduler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/navigation_engine_world_updates.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/managed_navigation_provider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/managed_routing_graph.cpp")

# Keep one explicit manifest, then classify every owned source exactly once.
# An unclassified source is an architecture error rather than an implicit
# addition to the product facade.
set(RGN_NATIVE_FOUNDATION_SOURCES)
set(RGN_NATIVE_FRAMEWORK_SOURCES)
set(RGN_NATIVE_WORLD_SOURCES)
set(RGN_NATIVE_PLANNING_SOURCES)
set(RGN_NATIVE_MOTION_SOURCES)
set(RGN_NATIVE_PROVIDER_SOURCES)
set(RGN_NATIVE_RUNTIME_SOURCES)
set(RGN_NATIVE_OBSERVABILITY_SOURCES)
set(RGN_NATIVE_C_API_SOURCES)
set(RGN_NATIVE_ENGINE_SOURCES)

foreach(source IN LISTS RGN_NATIVE_CORE_SOURCES)
    if(source MATCHES "/src/ffi/")
        list(APPEND RGN_NATIVE_C_API_SOURCES "${source}")
    elseif(source MATCHES "/src/engine/(events|agents|session|routing|scheduling|streaming|persistence|world)/")
        list(APPEND RGN_NATIVE_RUNTIME_SOURCES "${source}")
    elseif(source MATCHES "/src/engine/diagnostics/")
        list(APPEND RGN_NATIVE_OBSERVABILITY_SOURCES "${source}")
    elseif(source MATCHES "/src/engine/")
        list(APPEND RGN_NATIVE_ENGINE_SOURCES "${source}")
    elseif(source MATCHES "/src/framework/")
        list(APPEND RGN_NATIVE_FRAMEWORK_SOURCES "${source}")
    elseif(source MATCHES "/src/navigation/foundation/")
        list(APPEND RGN_NATIVE_FOUNDATION_SOURCES "${source}")
    elseif(source MATCHES "/src/world/")
        list(APPEND RGN_NATIVE_WORLD_SOURCES "${source}")
    elseif(source MATCHES "/src/motion/")
        list(APPEND RGN_NATIVE_MOTION_SOURCES "${source}")
    elseif(source MATCHES "/src/planning/")
        list(APPEND RGN_NATIVE_PLANNING_SOURCES "${source}")
    elseif(source MATCHES "/src/navigation/(providers|surface)/")
        list(APPEND RGN_NATIVE_PROVIDER_SOURCES "${source}")
    else()
        message(FATAL_ERROR "Unclassified native source: ${source}")
    endif()
endforeach()

set(RGN_NATIVE_REGISTRY_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/registry/compiled_query_pipeline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/registry/navigation_motion_model_registry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/registry/navigation_planner_registry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/registry/navigation_policy_registries.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/registry/navigation_provider_registry.cpp")

set(RGN_NATIVE_PLUGIN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/plugins/plugin_motion_model.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/plugins/plugin_navigation_provider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/plugins/plugin_navigation_planner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/plugins/plugin_query_services.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/plugins/plugin_volume_view.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/plugins/navigation_plugin_host.cpp")

set(RGN_NATIVE_AVOIDANCE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/context_steering.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/local_avoidance.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/local_avoidance_intents.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_forecast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/intent_forecast_strategies.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/strategies/destination_forecast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/strategies/stopping_forecast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/strategies/stopping_arrival.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/strategies/stopping_detour.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/strategies/stopping_pair_improvement.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/intent_forecast_collision.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/intent_forecast_replacement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/intent_forecast_projection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_admission.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_step.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_recovery.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_validation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_preparation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/intents/motion_intent_deferred.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/prepared_avoidance_intents.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/steering/steering_neighbourhood_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/steering/steering_recovery_integrator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/steering/steering_velocity_solver.cpp")

set(RGN_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/agent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/kd_tree.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/plane.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/physical_modes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/orca_motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/reciprocal_braking_motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/reachable_velocity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/reciprocal_simulator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/motion/avoidance/reciprocal/vector3.cpp")

set(RGN_NATIVE_GROUND_SOURCES
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_navigation_builder.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_raster_frame.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/partition/strategies.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/partition/watershed.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/partition/monotone.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/partition/layers.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_navigation_provider.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_navigation_query.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_corridor_materialization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_routing_graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_query_scratch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_route_cost.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_corridor_capture.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_navigation_debug.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_navigation_inspection.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/ground_query_trace_scope.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/topology/ground_portal_generator.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/topology/ground_portal_surface.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/traversal/ground_traversal_candidate_generator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/traversal/ground_traversal_link_builder.cpp")

set(RGN_NATIVE_GROUND_STREAMING_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/ground/ground_navigation_stream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/ground/ground_navigation_stream_inspection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/ground/ground_navigation_stream_build.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/ground/ground_navigation_stream_partition.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/ground/ground_navigation_stream_refinement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/streaming/ground/ground_portal_publication.cpp")

set(RGN_NATIVE_GROUND_INTERNAL_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_allocation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_assertions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_common.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_connectivity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_geometry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_lifecycle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_links.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_state.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_endian.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_mesh_builder_validation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_lifecycle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_projection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_polygons.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_path.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_sliced_path.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_straight_path.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_surface.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_raycast.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_dijkstra.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_neighbourhood.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_distance.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/query/ground_query_node.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_compact.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_allocation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_axis_aligned_rasterization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_erosion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_assertions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_contours.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_contours_trace.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_contours_simplify.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_contours_holes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_distance_field.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_filters.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_layer_region_filter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh_connectivity.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh_detail.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh_detail_geometry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh_polygon.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh_triangulation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_mesh_vertex_removal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_rasterization.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_span.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_region_filter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_region_growth.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/navigation/ground/build/ground_builder_regions.cpp")

# Keep the explicit module manifests authoritative. A newly added translation
# unit must be assigned to exactly one module before the project can configure,
# which prevents IDE-orphaned files and accidental omissions from production.
file(GLOB_RECURSE rgn_nonstandard_native_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx")
if(rgn_nonstandard_native_sources)
    list(JOIN rgn_nonstandard_native_sources "\n  " rgn_nonstandard_list)
    message(FATAL_ERROR
        "Native C++ sources must use the .cpp extension:\n  ${rgn_nonstandard_list}")
endif()

set(rgn_registered_native_sources
    ${RGN_NATIVE_CORE_SOURCES}
    ${RGN_NATIVE_REGISTRY_SOURCES}
    ${RGN_NATIVE_PLUGIN_SOURCES}
    ${RGN_NATIVE_AVOIDANCE_SOURCES}
    ${RGN_NATIVE_RECIPROCAL_AVOIDANCE_SOURCES}
    ${RGN_NATIVE_GROUND_SOURCES}
    ${RGN_NATIVE_GROUND_STREAMING_SOURCES}
    ${RGN_NATIVE_GROUND_INTERNAL_SOURCES})

list(LENGTH rgn_registered_native_sources rgn_registered_source_count)
list(REMOVE_DUPLICATES rgn_registered_native_sources)
list(LENGTH rgn_registered_native_sources rgn_unique_source_count)
if(NOT rgn_registered_source_count EQUAL rgn_unique_source_count)
    message(FATAL_ERROR
        "A native translation unit is registered in more than one module")
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_source_size.cmake")
rgn_check_native_source_sizes()

file(GLOB_RECURSE rgn_discovered_native_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

set(rgn_unregistered_native_sources ${rgn_discovered_native_sources})
list(REMOVE_ITEM rgn_unregistered_native_sources
    ${rgn_registered_native_sources})
if(rgn_unregistered_native_sources)
    list(JOIN rgn_unregistered_native_sources "\n  " rgn_unregistered_list)
    message(FATAL_ERROR
        "Native translation units missing from a module:\n  ${rgn_unregistered_list}")
endif()

set(rgn_missing_native_sources ${rgn_registered_native_sources})
list(REMOVE_ITEM rgn_missing_native_sources ${rgn_discovered_native_sources})
if(rgn_missing_native_sources)
    list(JOIN rgn_missing_native_sources "\n  " rgn_missing_list)
    message(FATAL_ERROR
        "Native module manifest references missing files:\n  ${rgn_missing_list}")
endif()
