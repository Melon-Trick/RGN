# C++ reference

The public headers are installed under `include/rgn/`. The `RGN::Kernel` target carries their CMake requirements. Host interfaces describe the application's responsibilities and builders create owners after validation.

Start with [profiles and planning](../navigation/README.md), then use the [execution protocol](../control/README.md#observed-execution).

## Diagnose a report

| Symptom | What to check |
| --- | --- |
| `noPath` | The declared graph was exhausted. Check goals, canonical state IDs, generated variants, models, supports and durations. |
| `missingData` | Check source coverage, regional geometry and callback availability. |
| `workLimit` | Read the stage and consumed work. Check preparation, graph expansion, output copying and host calls. |
| `memoryLimit` | Identify the failing quota. Search, output, smoothing, indexes and retained controls have separate limits. |
| `stale` | Compare input, output, source, model and world revisions. Repair or reopen based on whether canonical IDs remain stable. |
| `unsupported` | Check permissions and capabilities. An any-angle search, for example, needs a source that supports validated shortcuts. |
| Physical refusal | Inspect the preparation cause, swept body, contacts, endpoint velocities and model dynamics. |
| Unresolved authority | Inspect the pending command and reconcile its receipt with the actual host effect. |
| Growing retained bytes | Inspect PMR allocations, active phases, staged windows and object lifetimes. |

## Work, memory and diagnostics

`WorkBudget` accumulates credits for one attempt. An advance slices work according to the API while retaining the original grant. `QuotaResource` counts allocations passed to it. Account separately for the stack and for external callbacks and resources. A borrowed `std::span` does not retain its backing collection. Keep the upstream PMR resource alive through its final allocation. Owned overloads capture the documented dependencies without cloning their contents.

Log revisions, outcomes, phases, search cost, duration, work and bytes by stage. For a live journey, log commands, receipts and observations together. Compare equivalent inputs and capabilities when evaluating settings or algorithms.

## Public C++ headers

### rgn/mission

- `action.h`
- `condition.h`
- `decision.h`
- `robot.h`
- `state_machine.h`
- `submachine.h`

### rgn/motion

- `avoidance.h`
- `coordination.h`
- `flock.h`
- `formation.h`
- `neighbor_validation.h`
- `neighborhood.h`
- `passing_side.h`
- `queue.h`
- `smoothing.h`
- `steering.h`
- `steering_field.h`
- `steering_guard.h`
- `steering_program.h`
- `steering_recipe.h`
- `steering_section.h`
- `surface_steering.h`
- `traffic_steering.h`
- `yield.h`

### rgn/movement

- `anchor_boundary.h`
- `endpoint_trajectory.h`
- `engagement.h`
- `movement.h`
- `movement_builder.h`
- `movement_catalogue.h`
- `movement_sequence.h`
- `sampled_movement.h`

### rgn/navigation

- `configuration.h`
- `coordination.h`
- `coordination_permit.h`
- `coordination_replay.h`
- `domain.h`
- `execution.h`
- `execution_release.h`
- `movement_selection.h`
- `navigation.h`
- `path_following.h`
- `profile.h`
- `regional_route.h`
- `source_composition.h`
- `steering_configuration.h`
- `steering_execution.h`
- `waypoint_cursor.h`

### rgn/planning

- `coordination_schedule.h`
- `cubic_movement_source.h`
- `declared_movement_source.h`
- `destination_field.h`
- `destination_ranking.h`
- `ground_movement.h`
- `ground_search.h`
- `incremental_search.h`
- `joined_movement.h`
- `movement_graph.h`
- `movement_route.h`
- `movement_search.h`
- `regional_geometry.h`
- `regional_geometry_cache.h`
- `regional_geometry_provider.h`
- `regional_geometry_streaming.h`
- `regional_movement.h`
- `regional_route.h`
- `regional_route_search.h`
- `search.h`
- `search_change_page.h`
- `search_graph.h`
- `search_registry.h`
- `search_shortcut.h`
- `volume_movement.h`
- `volume_search.h`

### rgn/support

- `interval_arithmetic.h`
- `quota_resource.h`
- `shared_resource_allocator.h`
- `source_revision.h`
- `work_budget.h`
- `work_context.h`

### rgn

- `version.h`

### rgn/world

- `cardinal_rotation.h`
- `geometry.h`
- `ground.h`
- `planar_controls.h`
- `rigid_rotation.h`
- `volume.h`
