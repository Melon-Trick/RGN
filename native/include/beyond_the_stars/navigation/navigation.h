#pragma once

/// @file
/// Complete supported C++ runtime API.
///
/// This umbrella includes orchestration, registries, providers, streaming, snapshots, plugins,
/// observability and optional compiled backends. Prefer narrower headers in libraries to keep build
/// dependencies explicit; applications may use this umbrella at their integration boundary.

// IWYU pragma: begin_exports

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/navigation/avoidance/context_steering.h>
    #include <beyond_the_stars/navigation/avoidance/local_avoidance.h>
#endif

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>
#endif

#include <beyond_the_stars/navigation/engine/navigation_engine.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/events/navigation_event_stream.h>
#include <beyond_the_stars/navigation/foundation/generational_handle.h>
#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/geometry/triangle_soup.h>
#include <beyond_the_stars/navigation/observability/navigation_diagnostics.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_query_observer.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/dynamic/navigation_dynamic_replanner.h>
#include <beyond_the_stars/navigation/pathfinding/following/navigation_path_follower.h>
#include <beyond_the_stars/navigation/pathfinding/following/navigation_progress_monitor.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/navigation/pathfinding/queries/navigation_reachability_query.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_path_heuristic_calculator.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_path_traversal_cost_calculator.h>
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>
#include <beyond_the_stars/navigation/plugins/navigation_plugin_host.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_generator.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>
#include <beyond_the_stars/navigation/query/navigation_spatial_query.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_cone_caster.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>
#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/navigation/registry/compiled_query_pipeline.h>
#include <beyond_the_stars/navigation/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_planner_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_policy_registries.h>
#include <beyond_the_stars/navigation/registry/navigation_provider_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>
#include <beyond_the_stars/navigation/runtime/agent_route_planner.h>
#include <beyond_the_stars/navigation/runtime/motion/navigation_motion_model.h>
#include <beyond_the_stars/navigation/runtime/movement_controller.h>
#include <beyond_the_stars/navigation/runtime/navigation_action_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/runtime/navigation_modifier_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_navigator.h>
#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/navigation_reference_frame_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_resolution_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_service.h>
#include <beyond_the_stars/navigation/runtime/navigation_snapshot.h>
#include <beyond_the_stars/navigation/runtime/navigation_streaming_system.h>
#include <beyond_the_stars/navigation/runtime/navigation_world_archive.h>
#include <beyond_the_stars/navigation/runtime/surface_navigation_runtime.h>
#include <beyond_the_stars/navigation/runtime/volume_registry.h>
#include <beyond_the_stars/navigation/semantic/navigation_semantic.h>
#include <beyond_the_stars/navigation/spatial/spatial_math.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk.h>
#include <beyond_the_stars/navigation/streaming/navigation_chunk_builder.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/tactical/navigation_tactical_data_converter.h>
#include <beyond_the_stars/navigation/tactical/navigation_tactical_reasoning.h>
#include <beyond_the_stars/navigation/topology/navigation_connectivity_graph.h>
#include <beyond_the_stars/navigation/topology/volume_region_matrix.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory_tracker.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_build_region.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/navigation/volume/volume_builder.h>

// IWYU pragma: end_exports
