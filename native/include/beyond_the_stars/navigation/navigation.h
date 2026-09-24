#pragma once

#include <beyond_the_stars/engine/configuration/navigation_move_setup.h>
#include <beyond_the_stars/motion/trajectory/trajectory_tracking_setup.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/tactical/tactical_setup.h>

/// @file
/// Complete supported C++ runtime API.
///
/// This umbrella includes orchestration, registries, providers, streaming, snapshots, plugins,
/// observability and optional compiled backends. Prefer narrower headers in libraries to keep build
/// dependencies explicit; applications may use this umbrella at their integration boundary.

// IWYU pragma: begin_exports

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/context_steering.h>
    #include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#endif

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <beyond_the_stars/engine/agents/navigation_navigator.h>
#include <beyond_the_stars/engine/diagnostics/navigation_diagnostics.h>
#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/persistence/navigation_world_archive.h>
#include <beyond_the_stars/engine/persistence/world_archive_setup.h>
#include <beyond_the_stars/engine/plugins/navigation_plugin_host.h>
#include <beyond_the_stars/engine/registry/compiled_query_pipeline.h>
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/engine/registry/navigation_planner_registry.h>
#include <beyond_the_stars/engine/registry/navigation_policy_registries.h>
#include <beyond_the_stars/engine/registry/navigation_provider_registry.h>
#include <beyond_the_stars/engine/registry/navigation_registry_handles.h>
#include <beyond_the_stars/engine/routing/agent_route_planner.h>
#include <beyond_the_stars/engine/routing/navigation_kinematic_link_generator.h>
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/streaming/navigation_resolution_system.h>
#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/engine/streaming/surface_navigation_runtime.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/engine/world/navigation_reference_frame_system.h>
#include <beyond_the_stars/engine/world/navigation_snapshot.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/following/navigation_path_follower.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory_tracker.h>
#include <beyond_the_stars/navigation/foundation/generational_handle.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_mapf.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/navigation_query_observer.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/dynamic/navigation_dynamic_replanner.h>
#include <beyond_the_stars/planning/dynamic/replan_setup.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/planning/queries/navigation_path_batch.h>
#include <beyond_the_stars/planning/queries/navigation_reachability_query.h>
#include <beyond_the_stars/planning/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/planning/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h>
#include <beyond_the_stars/planning/semantic/navigation_semantic.h>
#include <beyond_the_stars/planning/semantic/semantic_setup.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_data_converter.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_reasoning.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>
#include <beyond_the_stars/world/query/spatial_query_setup.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_raycaster.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/raycasting/raycast_setup.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>
#include <beyond_the_stars/world/streaming/chunk_setup.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>
#include <beyond_the_stars/world/streaming/navigation_chunk_builder.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>
#include <beyond_the_stars/world/topology/volume_region_matrix.h>
#include <beyond_the_stars/world/volume/volume.h>
#include <beyond_the_stars/world/volume/volume_build_region.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

// IWYU pragma: end_exports
