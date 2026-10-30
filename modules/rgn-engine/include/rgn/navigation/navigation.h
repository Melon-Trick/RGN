#pragma once

#include <rgn/engine/configuration/navigation_move_setup.h>
#include <rgn/motion/trajectory/trajectory_tracking_setup.h>
#include <rgn/planning/coordination/navigation_congestion.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/tactical/tactical_setup.h>

/// @file
/// Complete supported C++ runtime API.
///
/// This umbrella includes orchestration, registries, providers, streaming, snapshots, plugins,
/// observability and optional compiled backends. Prefer narrower headers in libraries to keep build
/// dependencies explicit; applications may use this umbrella at their integration boundary.

// IWYU pragma: begin_exports

#if defined(RGN_HAS_AVOIDANCE)
    #include <rgn/motion/avoidance/context_steering.h>
    #include <rgn/motion/avoidance/local_avoidance.h>
#endif

#if defined(RGN_HAS_GROUND)
    #include <rgn/engine/streaming/ground/ground_navigation_stream.h>
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif

#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/diagnostics/navigation_diagnostics.h>
#include <rgn/engine/events/navigation_event_stream.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/persistence/navigation_world_archive.h>
#include <rgn/engine/persistence/world_archive_setup.h>
#include <rgn/engine/plugins/navigation_plugin_host.h>
#include <rgn/engine/registry/compiled_query_pipeline.h>
#include <rgn/engine/registry/navigation_motion_model_registry.h>
#include <rgn/engine/registry/navigation_planner_registry.h>
#include <rgn/engine/registry/navigation_policy_registries.h>
#include <rgn/engine/registry/navigation_provider_registry.h>
#include <rgn/engine/registry/navigation_registry_handles.h>
#include <rgn/engine/routing/agent_route_planner.h>
#include <rgn/engine/routing/navigation_kinematic_link_generator.h>
#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/streaming/navigation_resolution_system.h>
#include <rgn/engine/streaming/navigation_streaming_system.h>
#include <rgn/engine/streaming/surface_navigation_runtime.h>
#include <rgn/engine/world/navigation_dynamic_occlusion.h>
#include <rgn/engine/world/navigation_modifier_system.h>
#include <rgn/engine/world/navigation_reference_frame_system.h>
#include <rgn/engine/world/navigation_snapshot.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/framework/identity/typed_identifier.h>
#include <rgn/framework/registry/generational_handle.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_tracker.h>
#include <rgn/navigation/foundation/math_constants.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/providers/navigation_kinematic_link_builder.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/navigation/surface/surface_navigation_provider.h>
#include <rgn/planning/coordination/navigation_formation.h>
#include <rgn/planning/coordination/navigation_mapf.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/core/navigation_query_observer.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/dynamic/navigation_dynamic_replanner.h>
#include <rgn/planning/dynamic/replan_setup.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/planning/multi_domain/navigation_transition_generator.h>
#include <rgn/planning/post_processing/navigation_path_post_processor.h>
#include <rgn/planning/queries/navigation_path_batch.h>
#include <rgn/planning/queries/navigation_reachability_query.h>
#include <rgn/planning/search/navigation_path_heuristic_calculator.h>
#include <rgn/planning/search/navigation_path_traversal_cost_calculator.h>
#include <rgn/planning/search/navigation_query_filter.h>
#include <rgn/planning/semantic/navigation_semantic.h>
#include <rgn/planning/semantic/semantic_setup.h>
#include <rgn/planning/tactical/navigation_tactical_data_converter.h>
#include <rgn/planning/tactical/navigation_tactical_reasoning.h>
#include <rgn/world/geometry/geometry_provider.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/query/navigation_spatial_query.h>
#include <rgn/world/query/spatial_query_setup.h>
#include <rgn/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <rgn/world/raycasting/navigation_multi_chunk_raycaster.h>
#include <rgn/world/raycasting/navigation_raycaster.h>
#include <rgn/world/raycasting/raycast_setup.h>
#include <rgn/world/spatial/spatial_math.h>
#include <rgn/world/streaming/chunk_setup.h>
#include <rgn/world/streaming/navigation_chunk.h>
#include <rgn/world/streaming/navigation_chunk_builder.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>
#include <rgn/world/topology/volume_region_matrix.h>
#include <rgn/world/volume/volume.h>
#include <rgn/world/volume/volume_build_region.h>
#include <rgn/world/volume/volume_build_settings.h>
#include <rgn/world/volume/volume_builder.h>

// IWYU pragma: end_exports
