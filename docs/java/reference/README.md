# Java reference

Public packages are listed below. Records carry inputs and results. Close native owners on their owning thread once their dependent operations are settled.

Start with [profiles and planning](../navigation/README.md), then use the [execution protocol](../control/README.md#observed-execution).

## Diagnose a report

| Symptom | What to check |
| --- | --- |
| `NO_PATH` | The declared graph was exhausted. Check goals, canonical state IDs, generated variants, models, supports and durations. |
| `MISSING_DATA` | Check source coverage, regional geometry and callback availability. |
| `WORK_LIMIT` | Read the stage and consumed work. Check preparation, graph expansion, output copying and host calls. |
| `MEMORY_LIMIT` | Identify the failing quota. Search, output, smoothing, indexes and retained controls have separate limits. |
| `STALE` | Compare input, output, source, model and world revisions. Repair or reopen based on whether canonical IDs remain stable. |
| `UNSUPPORTED` | Check permissions and capabilities. An any-angle search, for example, needs a source that supports validated shortcuts. |
| Physical refusal | Inspect the preparation cause, swept body, contacts, endpoint velocities and model dynamics. |
| Unresolved authority | Inspect the pending command and reconcile its receipt with the actual host effect. |
| `WRONG_THREAD` or `REENTRANT` | Use the owning thread and remove calls back into an active owner from its own callback. |

## Work, memory and diagnostics

Java `long` preserves bits for IDs specified as unsigned 64-bit values. Sizes and work grants are nonnegative. Java argument or loading exceptions are distinct from native query refusals. Native, wire, scratch and output quotas cover their respective allocations. Budget retained JVM objects and callback work in the host. Close dependent handles before releasing the owning objects.

Log revisions, outcomes, phases, search cost, duration, work and bytes by stage. For a live journey, log commands, receipts and observations together. Compare equivalent inputs and capabilities when evaluating settings or algorithms.

## Public Java types

### rgn.coordination

- `CoordinationReplay`
- `CoordinationSchedule`
- `GroupStart`
- `GroupStop`
- `PermitProtection`
- `PhaseCoordination`

### rgn.dsl

- `GroundNavigation`
- `GroundProfile`
- `MixedNavigation`
- `VolumeNavigation`

### rgn.geometry

- `Bounds`
- `GeometryException`
- `PlacementRotation`
- `Rotation`
- `Triangle`
- `Vec3`

### rgn.geometry.ground

- `GroundFrame`
- `GroundMesh`

### rgn.geometry.volume

- `VolumeGeometry`
- `VolumeProvider`

### rgn.mission

- `MissionAction`
- `MissionActionPlan`
- `MissionActionRun`
- `MissionCondition`
- `MissionDecision`
- `MissionEvent`
- `MissionFact`
- `MissionInstance`
- `MissionStatistics`
- `MissionStatus`
- `MissionSubmachine`
- `MissionValue`
- `Robot`
- `RobotHost`
- `StateMachine`

### rgn.motion.avoidance

- `AvoidanceSnapshot`
- `AvoidanceTrace`
- `Contingency`
- `NeighborIndex`
- `NeighborSnapshot`
- `SeparationProof`

### rgn.motion.controls

- `PlanarControls`

### rgn.motion.following

- `OrientedFollowing`
- `PathFollowing`
- `ProfileFollowing`

### rgn.motion.smoothing

- `PlanSmoothing`
- `ProfileSmoothing`
- `SmoothingMode`
- `SmoothingPass`
- `SmoothingRegistry`

### rgn.motion.steering

- `ProfileSteering`
- `Steering`
- `SteeringAlgorithm`
- `SteeringChoice`
- `SteeringGuard`
- `SteeringPhase`
- `SteeringProgram`
- `SteeringRecipe`
- `SteeringRegistry`
- `SteeringTargets`

### rgn.motion.steering.modes

- `FieldSteering`
- `Flock`
- `QueueSteering`
- `SectionSteering`
- `SideSteering`
- `TrafficSteering`
- `YieldSteering`

### rgn.movement

- `AnchorValidator`
- `Contact`
- `CorridorClearance`
- `CubicMovement`
- `EndpointSupport`
- `GravityTransfer`
- `HostMovementModel`
- `MovementCoverage`
- `MovementDescription`
- `MovementEngagement`
- `MovementMetric`
- `MovementModel`
- `MovementPhase`
- `MovementPoseSampler`
- `MovementRefusal`
- `MovementStatus`
- `MovementTrajectory`
- `MovementValidator`
- `MovementWorld`
- `Observation`
- `SampledMovement`
- `SampledMovementStep`
- `State`

### rgn.movement.catalogue

- `MovementCatalogue`

### rgn.movement.preparation

- `MovementEndpointQueries`
- `MovementPreparation`
- `MovementSequenceRequest`
- `PreparationLimits`
- `PreparationSettings`
- `PreparedMovement`

### rgn.navigation

- `NavigationOptions`
- `NavigationPlan`

### rgn.navigation.configuration

- `ConfigurationIssue`
- `MovementRequest`
- `NavigationRequest`
- `NavigationSections`
- `PartialRoutePolicy`

### rgn.navigation.context

- `AgentPlanRequest`
- `DestinationRanking`
- `NavigationContext`
- `NavigationSourceComposition`

### rgn.navigation.execution

- `MovementExecution`
- `NavigationRecovery`
- `NavigationStop`
- `ProfileExecution`

### rgn.navigation.field

- `DestinationField`
- `DestinationTable`

### rgn.navigation.ground

- `GroundHost`
- `GroundPlanner`
- `GroundProfileHandle`
- `GroundRequest`
- `GroundSampling`
- `GroundSamplingProvider`
- `GroundSession`

### rgn.navigation.mixed

- `MixedPlanner`
- `MixedRequest`
- `MixedSession`

### rgn.navigation.profile

- `NavigationProfile`
- `ProfileComposition`

### rgn.navigation.regional

- `RegionalGeometry`
- `RegionalMovementReference`
- `RegionalRefinement`
- `RegionalRefinementInput`
- `RegionalRoute`
- `RegionalStreaming`
- `RegionalWorld`

### rgn.navigation.search

- `CorridorObjective`
- `CorridorPreference`
- `CorridorSelection`
- `IncrementalQuery`
- `IncrementalRegistry`
- `IncrementalStrategy`
- `ProfileRouting`
- `RevisableSearchGraph`
- `SampledSearchRequest`
- `SearchChanges`
- `SearchQuery`
- `SearchRegistry`
- `SearchSpace`
- `SearchStrategy`

### rgn.navigation.session

- `NavigationSession`

### rgn.navigation.source

- `MovementSource`

### rgn.navigation.volume

- `VolumeHost`
- `VolumePlanner`
- `VolumeRequest`

### rgn.runtime

- `RgnRuntime`

### rgn.support

- `QueryContext`
- `Revision`
- `Status`
