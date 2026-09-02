# Navigation configuration reference

This file is generated from `config/navigation.schema.json`. Defaults are materialized as typed, immutable values before entering navigation hot paths.

| Key | Type | Default | Range | Unit | Class | Description |
|---|---:|---:|---:|---|---|---|
| `pathfinding.search.algorithm` | int32 | `3` | 1 .. 4 | enum | setting | Default global search algorithm (Lazy Theta*). |
| `pathfinding.search.heuristic` | int32 | `1` | 1 .. 2 | enum | setting | Default built-in distance heuristic (Euclidean). |
| `pathfinding.search.heuristicWeight` | float | `1.0` | 0.0 .. 64.0 | ratio | setting | Multiplier applied to the distance estimate. |
| `pathfinding.search.connectivity` | int32 | `26` | 6 .. 26 | neighbors | setting | Default voxel neighborhood connectivity. |
| `pathfinding.search.maximumExpandedNodes` | uint64 | `250000` | 1 .. 1000000000 | nodes | soft_limit | Fine-search work budget. |
| `pathfinding.search.allowPartial` | bool | `False` | - | boolean | setting | Allow the best reachable prefix. |
| `pathfinding.traversal.agentRadius` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Hard query clearance radius. |
| `pathfinding.traversal.preferredClearance` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Soft desired obstacle clearance. |
| `pathfinding.traversal.clearanceWeight` | float | `0.0` | 0.0 .. 1000000.0 | cost | setting | Clearance preference cost weight. |
| `pathfinding.traversal.fixedTraversalCost` | float | `0.0` | 0.0 .. 1000000.0 | cost | setting | Fixed cost added to accepted traversal steps. |
| `pathfinding.routing.maximumInterVolumeGap` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Maximum implicit gap between provider volumes. |
| `pathfinding.postProcess.shortcutPath` | bool | `True` | - | boolean | setting | Enable visibility-based shortcutting. |
| `pathfinding.postProcess.smoothingSubdivisions` | int32 | `0` | 0 .. 1024 | passes | soft_limit | Curve subdivision passes. |
| `pathfinding.postProcess.costTolerance` | float | `0.05` | 0.0 .. 1000.0 | ratio | setting | Relative cost increase accepted after processing. |
| `pathfinding.postProcess.corridorSampleSpacing` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Corridor sample spacing; zero selects an implementation value. |
| `pathfinding.trajectory.maximumSpeed` | float | `1.0` | 1e-06 .. 1000000.0 | world/s | setting | Maximum recommended trajectory speed. |
| `pathfinding.trajectory.maximumLateralAcceleration` | float | `1.0` | 1e-06 .. 1000000.0 | world/s2 | setting | Maximum lateral acceleration in curves. |
| `pathfinding.hierarchy.enabled` | bool | `True` | - | boolean | setting | Enable coarse-to-fine guidance. |
| `pathfinding.hierarchy.minimumDistanceVoxels` | uint64 | `32` | 1 .. 1000000000 | voxels | setting | Minimum separation before hierarchy guidance. |
| `pathfinding.hierarchy.maximumExpandedNodes` | uint64 | `50000` | 1 .. 1000000000 | nodes | soft_limit | Coarse-search work budget. |
| `pathfinding.kinematic.minimumTurningRadius` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Minimum geometric turning radius. |
| `pathfinding.kinematic.maximumTurnRadiansPerStep` | float | `3.14159274` | 0.0 .. 3.14159274 | radians | setting | Maximum heading change per step. |
| `pathfinding.kinematic.maximumPitchRadians` | float | `1.57079637` | 0.0 .. 1.57079637 | radians | setting | Maximum absolute pitch. |
| `pathfinding.kinematic.verticalMovementCostMultiplier` | float | `1.0` | 0.0 .. 1000000.0 | ratio | setting | Cost multiplier for vertical movement. |
| `pathfinding.kinematic.allowReverse` | bool | `False` | - | boolean | setting | Allow reverse-motion states. |
| `pathfinding.kinematic.reverseCostMultiplier` | float | `2.0` | 0.0 .. 1000000.0 | ratio | setting | Additional reverse travel cost. |
| `pathfinding.kinematic.requireGoalDirection` | bool | `False` | - | boolean | setting | Require a final facing direction. |
| `pathfinding.kinematic.goalDirectionToleranceRadians` | float | `0.174532925` | 0.0 .. 3.14159274 | radians | setting | Final-facing angular tolerance. |
| `ground.raster.cellSize` | float | `0.3` | 1e-06 .. 1000000.0 | world | setting | Horizontal raster resolution. |
| `ground.raster.cellHeight` | float | `0.2` | 1e-06 .. 1000000.0 | world | setting | Vertical raster resolution. |
| `ground.raster.maximumWalkableSlopeDegrees` | float | `45.0` | 0.0 .. 89.999 | degrees | setting | Steepest walkable input surface. |
| `ground.agent.height` | float | `2.0` | 1e-06 .. 1000000.0 | world | setting | Baked agent height. |
| `ground.agent.radius` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Baked agent radius. |
| `ground.traversal.maximumClimb` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Maximum continuous ground climb. |
| `ground.traversal.maximumJumpRise` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Maximum generated jump rise. |
| `ground.traversal.maximumJumpDistance` | float | `1.5` | 0.0 .. 1000000.0 | world | setting | Maximum generated jump distance. |
| `ground.traversal.maximumFallDistance` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Maximum generated fall distance. |
| `ground.polygonization.maximumEdgeLength` | float | `12.0` | 1e-06 .. 1000000.0 | world | setting | Longest simplified polygon edge. |
| `ground.polygonization.maximumEdgeError` | float | `1.3` | 1e-06 .. 1000000.0 | world | setting | Maximum contour simplification error. |
| `ground.polygonization.minimumRegionSize` | int32 | `8` | 0 .. 1000000000 | cells | setting | Minimum retained region size. |
| `ground.polygonization.mergedRegionSize` | int32 | `20` | 0 .. 1000000000 | cells | setting | Region merge threshold. |
| `ground.polygonization.maximumVerticesPerPolygon` | int32 | `6` | 3 .. 12 | vertices | hard_limit | Maximum vertices stored by one ground polygon. |
| `ground.detail.sampleDistance` | float | `6.0` | 0.0 .. 1000000.0 | world | setting | Detail mesh sampling interval. |
| `ground.detail.sampleMaximumError` | float | `1.0` | 0.0 .. 1000000.0 | world | setting | Detail mesh maximum height error. |
| `ground.raster.spanMergeThreshold` | int32 | `1` | 0 .. 1000000000 | cells | setting | Height threshold for merging neighboring spans. |
| `ground.budget.maximumTriangles` | uint64 | `5000000` | 1 .. 1000000000 | triangles | soft_limit | Input triangle budget per build. |
| `ground.budget.maximumCellCount` | uint64 | `16777216` | 1 .. 1000000000 | cells | soft_limit | Raster-cell allocation budget. |
| `ground.budget.maximumPathPolygons` | uint64 | `2048` | 1 .. 1000000000 | polygons | soft_limit | Ground corridor polygon budget. |
| `ground.budget.maximumStraightPathPoints` | uint64 | `512` | 2 .. 1000000000 | points | soft_limit | Extracted ground point budget. |
| `ground.budget.maximumGeneratedLinks` | uint64 | `0` | 0 .. 1000000000 | links | soft_limit | Accepted automatic traversal link budget. |
| `ground.budget.candidateOversampling` | uint64 | `8` | 1 .. 1024 | ratio | soft_limit | Candidate-to-accepted traversal oversampling ratio. |
| `ground.budget.maximumCandidateLinks` | uint64 | `262144` | 1 .. 1000000000 | links | soft_limit | Absolute automatic traversal candidate budget. |
| `ground.diagnostics.maximumRejectedLinks` | uint64 | `2048` | 0 .. 1000000000 | links | soft_limit | Bounded reservoir of rejected link diagnostics. |
| `runtime.agent.height` | float | `1.8` | 0.0 .. 1000000.0 | world | setting | Generic agent height. |
| `runtime.agent.maximumSpeed` | float | `2.0` | 0.0 .. 1000000.0 | world/s | setting | Generic agent speed limit. |
| `runtime.agent.maximumAcceleration` | float | `8.0` | 0.0 .. 1000000.0 | world/s2 | setting | Generic agent acceleration limit. |
| `runtime.agent.maximumDeceleration` | float | `12.0` | 0.0 .. 1000000.0 | world/s2 | setting | Generic agent braking limit. |
| `runtime.agent.maximumJerk` | float | `64.0` | 0.0 .. 1000000.0 | world/s3 | setting | Generic agent jerk limit. |
| `runtime.agent.maximumTurnRateRadians` | float | `3.14159274` | 0.0 .. 1000000.0 | radians/s | setting | Generic agent turn-rate limit. |
| `runtime.controller.waypointTolerance` | float | `0.25` | 0.0 .. 1000000.0 | world | setting | Waypoint arrival tolerance. |
| `runtime.controller.lookAheadDistance` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | Steering look-ahead distance. |
| `runtime.controller.slowdownDistance` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | Arrival braking distance. |
| `runtime.scheduler.workerCount` | uint64 | `2` | 1 .. 65536 | workers | soft_limit | Default query worker count. |
| `runtime.scheduler.maximumQueuedQueries` | uint64 | `1024` | 1 .. 1000000000 | queries | soft_limit | Queued-query capacity. |
| `runtime.engine.maximumDiagnosticRecords` | uint64 | `4096` | 1 .. 1000000000 | records | soft_limit | Engine diagnostic retention budget. |
| `runtime.transition.maximumGap` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Default automatic provider transition gap. |
| `runtime.transition.endpointInset` | float | `0.05` | 0.0 .. 1000000.0 | world | setting | Transition endpoint inset. |
| `runtime.transition.costPerUnit` | float | `1.0` | 0.0 .. 1000000.0 | cost/world | setting | Distance-based transition cost. |
| `runtime.transition.maximumProviderPairs` | uint64 | `4096` | 1 .. 1000000000 | pairs | soft_limit | Automatic transition pair budget. |
| `runtime.transition.maximumGeneratedTransitions` | uint64 | `4096` | 1 .. 1000000000 | transitions | soft_limit | Automatic transition output budget. |
