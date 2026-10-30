# Navigation configuration reference

This file is generated from `config/navigation.schema.json`. Defaults are materialized as typed, immutable values before entering navigation hot paths.

| Key | Type | Default | Range | Unit | Class | Description |
|---|---:|---:|---:|---|---|---|
| `runtime.studioReservedExecution.enabled` | bool | `False` | - | bool | setting | Explicit Studio permission to execute already reserved independent once/idle actors through the owned exact-kinematic continuation. Disabled preserves individual execution. Actions, models, repeating behavior, traffic rerouting and moving formations are refused explicitly; no reactive fallback, implicit recapture or order search occurs. |
| `runtime.studioReservedExecution.maximumWorkspaceBytes` | uint64 | `0` | 0 .. - | bytes | setting | One cumulative ledger for the Studio reserved continuation adapter and its native owner, metadata, copied identifiers and workspaces. Zero omits this ledger. Existing tables, actor records, trace buffers and navigation storage keep separate accounting; this is not a process RSS limit. |
| `runtime.studioReservedExecution.maximumSeconds` | double | `0` | 0 .. - | seconds | setting | Total monotonic wall-clock lifetime of a captured Studio reserved continuation, including pauses. Zero disables its deadline. Converted once at capture; never restarted on a frame, hold renewal, refusal or UI poll. |
| `runtime.studioPublication.maximumWorkspaceBytes` | uint64 | `0` | 0 .. - | bytes | setting | Studio physical-frame publication owner and reusable staging ledger. Applies to the ordinary actor-frame path; moving formations explicitly refuse a positive value because they have a separate native execution owner. Zero omits this ledger, preserving unrestricted host allocation; a positive value admits the owner and scratch without resetting credit per frame. Trace buffers, preexisting navigation state and allocator overhead have separate accounting; this is not an RSS limit. |
| `runtime.studioRecording.maximumTrailPoints` | uint64 | `10000` | 0 .. - | count | setting | Studio per-actor trace append limit, including the initial sample. Zero disables recording. Existing resumed history is preserved; no further samples append once the limit is reached. Trace storage has its own host accounting, distinct from the motion publication workspace and process RSS. |
| `runtime.arrivalPlacement.enabled` | bool | `False` | - | bool | setting | Explicit startup arrival placement for reactive Studio routes; disabled preserves existing behavior. |
| `runtime.arrivalPlacement.allowRestedRetarget` | bool | `False` | - | bool | setting | Explicit permission to brake a complete reactive once/Ground cohort and replace generated endpoints at observed rest inside original regions; never skips mandatory routes/actions. |
| `runtime.arrivalPlacement.allowStationaryGuidance` | bool | `False` | - | bool | setting | Explicit single-shot recovery of stalled generated once/Ground routes: brake the complete cohort, preserve original regions and certify stationary obstacles and native physical intents. Disabled preserves existing failure reporting. |
| `runtime.arrivalPlacement.guidancePairChecks` | uint64 | `100000` | 1 .. - | count | setting | Cumulative narrow sphere checks for preparing one guidance plan, shared by proposal and fitting. Execution has no search and visits at most the configured maximumAgents bodies per chord; lifetime counters remain diagnostic. Native physical-intent quotas remain independent. |
| `runtime.arrivalPlacement.algorithm` | int32 | `0` | 0 .. 1 | enum | setting | Native cohort placement: tangent grid (0), minimum-cost perimeter (1). |
| `runtime.arrivalPlacement.option` | uint64 | `1` | 1 .. - | count | setting | Positive geometric proposal index selected for the whole reactive group. |
| `runtime.arrivalPlacement.maximumOptions` | uint64 | `4` | 2 .. - | count | setting | Exclusive proposal bound and orientation period for the shared geometric strategy. |
| `runtime.arrivalPlacement.margin` | float | `0.05` | 0 .. - | world_unit | setting | Additional body and tracking separation used by startup arrival proposals. |
| `runtime.arrivalPlacement.maximumAgents` | uint64 | `64` | 1 .. - | count | setting | Maximum actors inspected by one startup placement or explicitly permitted rested retarget transaction. |
| `runtime.arrivalPlacement.maximumPreparationBytes` | uint64 | `2097152` | 1 .. - | bytes | setting | Per owning preparation ledger, bounds staging and owned payload for startup placement and explicitly permitted endpoint or stationary-guidance recovery. Retained payloads from other owners can overlap; this is not a scene/RSS cap. Query/fitting limits remain active; shared preexisting support and allocator metadata are excluded. |
| `avoidance.intent.retrySteps` | uint64 | `60` | 0 .. - | count | setting | Reactive steps between optional forecast retries after refusal; zero disables retry pacing. Changed intentions or an infeasible reactive step retry immediately. |
| `avoidance.intent.maximumAgents` | uint64 | `64` | 1 .. - | count | setting | Maximum participants admitted to physical intention composition. |
| `avoidance.intent.maximumForecastSteps` | uint64 | `8192` | 1 .. - | count | setting | Shared step allowance for complete physical intention forecasts. |
| `avoidance.intent.maximumPairChecks` | uint64 | `100000` | 1 .. - | count | setting | Shared continuous segment-pair checks for intention forecasts. |
| `avoidance.intent.maximumBytes` | uint64 | `2097152` | 1 .. - | bytes | setting | Maximum retained payload bytes for physical intention forecasts. |
| `avoidance.motion.algorithm` | int32 | `0` | 0 .. 1 | enum | setting | Physical avoidance strategy: ORCA or reciprocal braking. |
| `avoidance.motion.maximumIterations` | uint64 | `512` | 1 .. 1000000 | count | setting | Maximum admitted physical avoidance projection sweeps. |
| `runtime.reservationRouteCatalog.algorithm` | int32 | `0` | 0 .. 1 | enum | setting | Physical route alternative generator: spatial exclusions (0), fixed-world Ground arrival subregions (1). |
| `runtime.reservationRouteCatalog.maximumRoutes` | uint64 | `4` | 1 .. - | count | setting | Maximum retained route candidates per agent. |
| `runtime.reservationRouteCatalog.exclusionRadius` | float | `1.0` | 0.0 .. - | world_unit | setting | Positive radius of a spatial exclusion while generating alternatives. |
| `runtime.reservationRouteCatalog.maximumBytes` | uint64 | `67108864` | 1 .. - | bytes | setting | Maximum retained bytes admitted by route alternative generation. |
| `runtime.reservationCbs.searchAlgorithm` | int32 | `0` | 0 .. 1 | enum | setting | Physical CBS search family: exact (0) or bounded prepared arrival objective (1). |
| `runtime.reservationCbs.maximumObjectiveFactor` | double | `1.0` | 1.0 .. - | ratio | setting | Finite prepared catalog objective factor, at least one; exact search requires one. |
| `runtime.reservationCbs.maximumNodes` | uint64 | `4096` | - | count | setting | Maximum admitted CBS constraint-tree nodes in fixed mode; ignored in automatic mode. |
| `runtime.reservationCbs.maximumExpansions` | uint64 | `1000000` | - | count | setting | Maximum physical CBS low-level and collision work in fixed mode; ignored in automatic mode. |
| `runtime.reservationCbs.maximumBytes` | uint64 | `67108864` | - | bytes | setting | Maximum physical CBS admitted search payload. |
| `runtime.reservationCbs.budgetMode` | int32 | `0` | 0 .. 1 | enum | setting | Physical CBS resource policy: fixed node/work counts (0), or automatic growth within preview time and admitted memory (1). |
| `runtime.reservationCbs.maximumSeconds` | double | `1.0` | 0 .. - | seconds | setting | Automatic CBS preview duration after route preparation; requires finite positive seconds in automatic mode, ignored by fixed mode. Outer deadlines remain effective. |
| `runtime.reservationRecovery.algorithm` | int32 | `0` | 0 .. 1 | enum | setting | Physical reservation admission strategy: priorities or CBS. |
| `motion.movingFormation.executionMode` | int32 | `1` | 0 .. 1 | enum | setting | Physical execution family: rest at guide knots (0) or continuous trajectories (1). |
| `motion.movingFormation.maximumRetimingPasses` | uint64 | `8` | 1 .. 1024 | count | setting | Bounded shared retiming attempts for a synchronized continuous formation. |
| `motion.movingFormation.retimingScale` | float | `0.65` | 0.0 .. 1.0 | ratio | setting | Speed scaling per retiming attempt; must be strictly between zero and one. |
| `motion.movingFormation.mode` | int32 | `1` | 0 .. 1 | enum | setting | Synchronized moving formation mode. |
| `motion.movingFormation.maximumProbeDistance` | float | `16.0` | - | world_unit | setting | Synchronized moving formation maximumProbeDistance. |
| `motion.movingFormation.probeResolution` | float | `0.05` | - | world_unit | setting | Synchronized moving formation probeResolution. |
| `motion.movingFormation.lookAheadDistance` | float | `4.0` | - | world_unit | setting | Synchronized moving formation lookAheadDistance. |
| `motion.movingFormation.maximumFrames` | uint64 | `1024` | - | count | setting | Synchronized moving formation maximumFrames. |
| `motion.movingFormation.maximumChecks` | uint64 | `1000000` | - | count | setting | Synchronized moving formation maximumChecks. |
| `motion.driven.parkingEnabled` | bool | `False` | - | bool | setting | Explicit host support for holding settled model poses. |
| `motion.driven.parkingSpeed` | float | `0.001` | - | m/s | setting | Maximum linear speed for explicit parking. |
| `motion.driven.parkingAngularSpeed` | float | `0.001` | - | rad/s | setting | Maximum angular speed for explicit parking. |
| `motion.driver.horizon` | float | `0.25` | - | seconds | setting | Shared actuator search horizon. |
| `motion.driver.predictionSteps` | int32 | `4` | - | count | setting | Shared actuator search predictionSteps. |
| `motion.driver.sweeps` | int32 | `2` | - | count | setting | Shared actuator search sweeps. |
| `motion.driver.orientationWeight` | double | `0.1` | - | ratio | setting | Shared actuator search orientationWeight. |
| `motion.driver.angularVelocityWeight` | double | `0.02` | - | ratio | setting | Shared actuator search angularVelocityWeight. |
| `runtime.traffic.enabled` | bool | `False` | - | bool | setting | Route traffic arbitration enabled. |
| `runtime.traffic.intervalSeconds` | double | `2.0` | - | seconds | setting | Route traffic arbitration intervalSeconds. |
| `runtime.traffic.cooldownSeconds` | double | `5.0` | - | seconds | setting | Route traffic arbitration cooldownSeconds. |
| `runtime.traffic.minimumGainSeconds` | double | `0.5` | - | seconds | setting | Route traffic arbitration minimumGainSeconds. |
| `runtime.traffic.minimumGainRatio` | double | `0.1` | - | ratio | setting | Route traffic arbitration minimumGainRatio. |
| `runtime.traffic.forecastTimeStep` | float | `0.05` | - | seconds | setting | Route traffic arbitration forecastTimeStep. |
| `runtime.traffic.maximumForecastSteps` | uint64 | `4096` | - | count | setting | Route traffic arbitration maximumForecastSteps. |
| `runtime.residency.predictionSeconds` | float | `0.0` | - | seconds | setting | Opt-in shared terrain residency predictionSeconds. |
| `runtime.residency.retentionDistance` | float | `0.0` | - | policy | setting | Opt-in shared terrain residency retentionDistance. |
| `runtime.residency.rebuildCostWeight` | float | `0.0` | - | policy | setting | Opt-in shared terrain residency rebuildCostWeight. |
| `runtime.residency.evictUnderPressure` | bool | `False` | - | policy | setting | Opt-in shared terrain residency evictUnderPressure. |
| `runtime.navigator.maximumInterVolumeGap` | float | `0.0` | - | world_unit | setting | Native autonomous navigator maximumInterVolumeGap. |
| `runtime.navigator.arrivalDistance` | float | `0.25` | - | world_unit | setting | Native autonomous navigator arrivalDistance. |
| `runtime.navigator.trackedTargetRepathDistance` | float | `1.0` | - | world_unit | setting | Native autonomous navigator trackedTargetRepathDistance. |
| `runtime.navigator.replanCheckInterval` | float | `0.25` | - | seconds | setting | Native autonomous navigator replanCheckInterval. |
| `runtime.navigator.maximumReplans` | uint64 | `32` | - | count | setting | Native autonomous navigator maximumReplans. |
| `runtime.navigator.queryPriority` | int32 | `0` | - | count | setting | Native autonomous navigator queryPriority. |
| `runtime.navigator.maximumQueryRuntime` | uint64 | `50` | - | ms | setting | Native autonomous navigator maximumQueryRuntime. |
| `trajectory.tracking.maximumDeviation` | float | `1.0` | - | world_unit | setting | Native trajectory tracking maximumDeviation; projection is discrete and bounded. |
| `trajectory.tracking.targetMovementThreshold` | float | `0.25` | - | world_unit | setting | Native trajectory tracking targetMovementThreshold; projection is discrete and bounded. |
| `trajectory.tracking.projectionSpacing` | float | `0.25` | - | world_unit | setting | Native trajectory tracking projectionSpacing; projection is discrete and bounded. |
| `trajectory.tracking.maximumProjectionSamples` | uint64 | `4096` | - | count | setting | Native trajectory tracking maximumProjectionSamples; projection is discrete and bounded. |
| `planning.tactical.maximumEnumeratedVoxels` | uint64 | `2000000` | - | count | setting | Native tactical maximumEnumeratedVoxels; shared C++ and Java default. |
| `planning.tactical.maximumRegions` | uint64 | `10000` | - | count | setting | Native tactical maximumRegions; shared C++ and Java default. |
| `planning.tactical.maximumVisibilityPairs` | uint64 | `2000000` | - | count | setting | Native tactical maximumVisibilityPairs; shared C++ and Java default. |
| `planning.tactical.buildVisibility` | bool | `True` | - | bool | setting | Native tactical buildVisibility; shared C++ and Java default. |
| `planning.tacticalQuery.visibility` | int32 | `2` | 0 .. 2 | enum | setting | Native tactical visibility; shared C++ and Java default. |
| `planning.tacticalQuery.distanceWeight` | float | `1.0` | - | ratio | setting | Native tactical distanceWeight; shared C++ and Java default. |
| `planning.tacticalQuery.visibilityWeight` | float | `1.0` | - | ratio | setting | Native tactical visibilityWeight; shared C++ and Java default. |
| `planning.tacticalQuery.spaceWeight` | float | `0.25` | - | ratio | setting | Native tactical spaceWeight; shared C++ and Java default. |
| `planning.tacticalQuery.maximumResults` | uint64 | `8` | - | count | setting | Native tactical maximumResults; shared C++ and Java default. |
| `planning.repair.maximumValidatedSegments` | uint64 | `64` | - | count | setting | Maximum suffix segments validated during local repair. |
| `planning.repair.maximumRepairCandidates` | uint64 | `16` | - | count | setting | Maximum attempted partial rejoin candidates. |
| `planning.repair.enablePartialReplan` | bool | `True` | - | bool | setting | Try a bounded partial rejoin before full replanning. |
| `surface.streaming.maximumLoadedTiles` | uint64 | `256` | - | count | setting | Surface runtime residency maximumLoadedTiles. |
| `surface.streaming.memoryBudgetBytes` | uint64 | `268435456` | - | bytes | setting | Surface runtime residency memoryBudgetBytes. |
| `motion.groundVehicle.mass` | float | `1400.0` | - | kg | setting | groundVehicle motion model mass; shared native and Java default. |
| `motion.groundVehicle.wheelBase` | float | `2.7` | - | m | setting | groundVehicle motion model wheelBase; shared native and Java default. |
| `motion.groundVehicle.trackWidth` | float | `1.6` | - | m | setting | groundVehicle motion model trackWidth; shared native and Java default. |
| `motion.groundVehicle.centerOfMassHeight` | float | `0.55` | - | m | setting | groundVehicle motion model centerOfMassHeight; shared native and Java default. |
| `motion.groundVehicle.wheelRadius` | float | `0.32` | - | m | setting | groundVehicle motion model wheelRadius; shared native and Java default. |
| `motion.groundVehicle.maximumEngineForce` | float | `9000.0` | - | N | setting | groundVehicle motion model maximumEngineForce; shared native and Java default. |
| `motion.groundVehicle.maximumBrakeForce` | float | `14000.0` | - | N | setting | groundVehicle motion model maximumBrakeForce; shared native and Java default. |
| `motion.groundVehicle.aerodynamicDrag` | float | `0.42` | - | N/(m/s)^2 | setting | groundVehicle motion model aerodynamicDrag; shared native and Java default. |
| `motion.groundVehicle.rollingResistance` | float | `180.0` | - | N | setting | groundVehicle motion model rollingResistance; shared native and Java default. |
| `motion.groundVehicle.maximumSteeringRadians` | float | `0.6` | - | rad | setting | groundVehicle motion model maximumSteeringRadians; shared native and Java default. |
| `motion.groundVehicle.finalDriveRatio` | float | `3.42` | - | ratio | setting | groundVehicle motion model finalDriveRatio; shared native and Java default. |
| `motion.groundVehicle.idleEngineSpeed` | float | `83.7758` | - | rad/s | setting | groundVehicle motion model idleEngineSpeed; shared native and Java default. |
| `motion.groundVehicle.redlineEngineSpeed` | float | `733.038` | - | rad/s | setting | groundVehicle motion model redlineEngineSpeed; shared native and Java default. |
| `motion.groundVehicle.gearRatio1` | float | `3.2` | - | ratio | setting | groundVehicle motion model gearRatio1; shared native and Java default. |
| `motion.groundVehicle.gearRatio2` | float | `2.1` | - | ratio | setting | groundVehicle motion model gearRatio2; shared native and Java default. |
| `motion.groundVehicle.gearRatio3` | float | `1.5` | - | ratio | setting | groundVehicle motion model gearRatio3; shared native and Java default. |
| `motion.groundVehicle.gearRatio4` | float | `1.15` | - | ratio | setting | groundVehicle motion model gearRatio4; shared native and Java default. |
| `motion.groundVehicle.gearRatio5` | float | `0.92` | - | ratio | setting | groundVehicle motion model gearRatio5; shared native and Java default. |
| `motion.groundVehicle.gearRatio6` | float | `0.75` | - | ratio | setting | groundVehicle motion model gearRatio6; shared native and Java default. |
| `motion.sixDof.mass` | float | `1000.0` | - | kg | setting | sixDof motion model mass; shared native and Java default. |
| `motion.sixDof.maximumThrust` | float | `20000.0` | - | N | setting | sixDof motion model maximumThrust; shared native and Java default. |
| `motion.sixDof.maximumLift` | float | `18000.0` | - | N | setting | sixDof motion model maximumLift; shared native and Java default. |
| `motion.sixDof.wingArea` | float | `16.0` | - | m^2 | setting | sixDof motion model wingArea; shared native and Java default. |
| `motion.sixDof.liftCoefficient` | float | `0.8` | - | ratio | setting | sixDof motion model liftCoefficient; shared native and Java default. |
| `motion.sixDof.dragCoefficient` | float | `0.04` | - | ratio | setting | sixDof motion model dragCoefficient; shared native and Java default. |
| `motion.sixDof.stallSpeed` | float | `18.0` | - | m/s | setting | sixDof motion model stallSpeed; shared native and Java default. |
| `motion.sixDof.gravityScale` | float | `1.0` | - | ratio | setting | sixDof motion model gravityScale; shared native and Java default. |
| `motion.sixDof.inertiaX` | float | `2000.0` | - | kg*m^2 | setting | sixDof motion model inertiaX; shared native and Java default. |
| `motion.sixDof.inertiaY` | float | `3000.0` | - | kg*m^2 | setting | sixDof motion model inertiaY; shared native and Java default. |
| `motion.sixDof.inertiaZ` | float | `4000.0` | - | kg*m^2 | setting | sixDof motion model inertiaZ; shared native and Java default. |
| `motion.sixDof.maximumControlTorqueX` | float | `8000.0` | - | N*m | setting | sixDof motion model maximumControlTorqueX; shared native and Java default. |
| `motion.sixDof.maximumControlTorqueY` | float | `8000.0` | - | N*m | setting | sixDof motion model maximumControlTorqueY; shared native and Java default. |
| `motion.sixDof.maximumControlTorqueZ` | float | `6000.0` | - | N*m | setting | sixDof motion model maximumControlTorqueZ; shared native and Java default. |
| `motion.environment.surfaceFriction` | float | `1.0` | - | ratio | setting | environment motion model surfaceFriction; shared native and Java default. |
| `motion.environment.fluidDensity` | float | `1.225` | - | kg/m^3 | setting | environment motion model fluidDensity; shared native and Java default. |
| `motion.environment.gravityX` | float | `0.0` | - | m/s^2 | setting | environment motion model gravityX; shared native and Java default. |
| `motion.environment.gravityY` | float | `0.0` | - | m/s^2 | setting | environment motion model gravityY; shared native and Java default. |
| `motion.environment.gravityZ` | float | `-9.80665` | - | m/s^2 | setting | environment motion model gravityZ; shared native and Java default. |
| `inspection.capture.maximumPrimitives` | uint64 | `100000` | 0 .. 2147483647 | primitives | soft_limit | Shared inspection output limit; zero queries metadata without copying geometry. |
| `inspection.capture.maximumWorkItems` | uint64 | `1000000` | 0 .. 2147483647 | items | soft_limit | Maximum native inspection items visited, including items that emit no geometry. |
| `inspection.capture.maximumScratchBytes` | uint64 | `67108864` | 0 .. 2147483647 | bytes | soft_limit | Maximum temporary dynamic storage during inspection; output has its own primitive limit. |
| `avoidance.orca.timeStep` | float | `0.1` | 1e-06 .. 1000000 | s | setting | orca native avoidance timeStep; copied by its Java configuration. |
| `avoidance.orca.neighbourDistance` | float | `15.0` | 0 .. 1000000 | world | setting | orca native avoidance neighbourDistance; copied by its Java configuration. |
| `avoidance.orca.maximumNeighbours` | uint64 | `16` | 1 .. 1000000 | count | setting | orca native avoidance maximumNeighbours; copied by its Java configuration. |
| `avoidance.orca.timeHorizon` | float | `5.0` | 1e-06 .. 1000000 | s | setting | orca native avoidance timeHorizon; copied by its Java configuration. |
| `avoidance.orca.defaultRadius` | float | `0.5` | 0 .. 1000000 | world | setting | orca native avoidance defaultRadius; copied by its Java configuration. |
| `avoidance.orca.defaultMaximumSpeed` | float | `2.0` | 0 .. 1000000 | world/s | setting | orca native avoidance defaultMaximumSpeed; copied by its Java configuration. |
| `avoidance.orcaAgent.neighbourDistance` | float | `15.0` | 0 .. 1000000 | world | setting | orcaAgent native avoidance neighbourDistance; copied by its Java configuration. |
| `avoidance.orcaAgent.maximumNeighbours` | uint64 | `16` | 1 .. 1000000 | count | setting | orcaAgent native avoidance maximumNeighbours; copied by its Java configuration. |
| `avoidance.orcaAgent.timeHorizon` | float | `5.0` | 1e-06 .. 1000000 | s | setting | orcaAgent native avoidance timeHorizon; copied by its Java configuration. |
| `avoidance.orcaAgent.radius` | float | `0.5` | 0 .. 1000000 | world | setting | orcaAgent native avoidance radius; copied by its Java configuration. |
| `avoidance.orcaAgent.maximumSpeed` | float | `2.0` | 0 .. 1000000 | world/s | setting | orcaAgent native avoidance maximumSpeed; copied by its Java configuration. |
| `avoidance.context.timeStep` | float | `0.05` | 1e-06 .. 1000000 | s | setting | context native avoidance timeStep; copied by its Java configuration. |
| `avoidance.context.predictionTime` | float | `1.5` | 1e-06 .. 1000000 | s | setting | context native avoidance predictionTime; copied by its Java configuration. |
| `avoidance.context.wallPadding` | float | `0.1` | 0 .. 1000000 | world | setting | context native avoidance wallPadding; copied by its Java configuration. |
| `avoidance.context.pathWeight` | float | `2.0` | 1e-06 .. 1000000 | ratio | setting | context native avoidance pathWeight; copied by its Java configuration. |
| `avoidance.context.velocityContinuityWeight` | float | `0.15` | 0 .. 1000000 | ratio | setting | context native avoidance velocityContinuityWeight; copied by its Java configuration. |
| `avoidance.context.stuckSpeedThreshold` | float | `0.05` | 0 .. 1000000 | world/s | setting | context native avoidance stuckSpeedThreshold; copied by its Java configuration. |
| `avoidance.context.stuckDuration` | float | `0.75` | 1e-06 .. 1000000 | s | setting | context native avoidance stuckDuration; copied by its Java configuration. |
| `avoidance.context.recoveryDuration` | float | `1.0` | 1e-06 .. 1000000 | s | setting | context native avoidance recoveryDuration; copied by its Java configuration. |
| `avoidance.context.maximumNeighbours` | uint64 | `64` | 1 .. 1000000 | count | setting | context native avoidance maximumNeighbours; copied by its Java configuration. |
| `avoidance.contextAgent.radius` | float | `0.5` | 0 .. 1000000 | world | setting | contextAgent native avoidance radius; copied by its Java configuration. |
| `avoidance.contextAgent.maximumSpeed` | float | `2.0` | 0 .. 1000000 | world/s | setting | contextAgent native avoidance maximumSpeed; copied by its Java configuration. |
| `avoidance.contextAgent.maximumAcceleration` | float | `8.0` | 1e-06 .. 1000000 | world/s2 | setting | contextAgent native avoidance maximumAcceleration; copied by its Java configuration. |
| `avoidance.contextAgent.priority` | float | `1.0` | 1e-06 .. 1000000 | ratio | setting | contextAgent native avoidance priority; copied by its Java configuration. |
| `avoidance.pair.avoidanceWeight` | float | `8.0` | 0 .. 1000000 | ratio | setting | pair native avoidance avoidanceWeight; copied by its Java configuration. |
| `avoidance.pair.repulsionWeight` | float | `1.0` | 0 .. 1000000 | ratio | setting | pair native avoidance repulsionWeight; copied by its Java configuration. |
| `avoidance.pair.cohesionWeight` | float | `0.0` | 0 .. 1000000 | ratio | setting | pair native avoidance cohesionWeight; copied by its Java configuration. |
| `avoidance.pair.repulsionDistance` | float | `2.0` | 0 .. 1000000 | world | setting | pair native avoidance repulsionDistance; copied by its Java configuration. |
| `avoidance.pair.cohesionDistance` | float | `6.0` | 0 .. 1000000 | world | setting | pair native avoidance cohesionDistance; copied by its Java configuration. |
| `trajectory.smoothing.mode` | int32 | `1` | 0 .. 11 | enum | setting | Optional smoothing mode; physical collision constraints remain mandatory. |
| `trajectory.smoothing.maximumKnotOffset` | float | `1.5` | 1e-06 .. 1000000 | world | setting | Optional smoothing maximumKnotOffset; physical collision constraints remain mandatory. |
| `trajectory.smoothing.preferredClearance` | float | `0.5` | 0 .. 1000000 | world | setting | Optional smoothing preferredClearance; physical collision constraints remain mandatory. |
| `trajectory.smoothing.curvatureWeight` | float | `2` | 0 .. 1000000 | ratio | setting | Optional smoothing curvatureWeight; physical collision constraints remain mandatory. |
| `trajectory.smoothing.clearanceWeight` | float | `1` | 0 .. 1000000 | ratio | setting | Optional smoothing clearanceWeight; physical collision constraints remain mandatory. |
| `trajectory.smoothing.iterations` | uint64 | `8` | 1 .. 64 | iterations | setting | Optional smoothing iterations; physical collision constraints remain mandatory. |
| `trajectory.ground.maximumSteeringRefinements` | uint64 | `8` | 1 .. 1000000 | iterations | soft_limit | Maximum reductions of an unsafe direct look-ahead steering shortcut. |
| `trajectory.ground.maximumSurfaceDeviation` | float | `0.1` | 0 .. 1000000 | world | setting | Maximum certified deviation from the detailed Ground support surface; not permission to bridge steps. |
| `trajectory.ground.maximumCorridorTriangles` | uint64 | `65536` | 1 .. 1000000000 | triangles | soft_limit | Maximum selected detail triangles preprocessed by the Ground motion certificate. Cross-snapshot candidate pair checks are also bounded to three times this value; exhaustion preserves local execution spans. |
| `trajectory.fitting.agentRadius` | float | `0` | 0 .. 1000000 | world | setting | Clearance radius for continuous curve validation. |
| `trajectory.fitting.tangentScale` | float | `1` | 0 .. 2 | ratio | setting | Scale of fitted shared tangents. |
| `trajectory.fitting.maximumChordLength` | float | `0.5` | 1e-06 .. 1000000 | world | setting | Maximum validated trajectory chord length. |
| `trajectory.fitting.maximumCurveDeviation` | float | `0.025` | 1e-06 .. 1000000 | world | setting | Maximum certified curve-to-chord deviation. |
| `trajectory.fitting.maximumSamples` | uint64 | `65536` | 2 .. 1000000000 | samples | soft_limit | Trajectory sample allocation budget. |
| `trajectory.fitting.maximumRepairIterations` | uint64 | `12` | 1 .. 1000000 | iterations | soft_limit | Maximum local tangent repairs. |
| `runtime.motionSchedule.braking` | bool | `False` | - | policy | setting | Preview and execute bounded braking instead of following the retained route. |
| `runtime.motionSchedule.timeStep` | float | `0.016666667` | - | seconds | setting | Fixed controller integration interval for reservation schedule previews. |
| `runtime.motionSchedule.maximumSteps` | uint64 | `16384` | - | count | setting | Maximum controller updates retained in a reservation schedule preview. |
| `runtime.motionSchedule.goalHoldSeconds` | double | `1.0` | - | seconds | setting | Stationary goal occupancy after controller braking completes. |
| `runtime.reservationRecovery.maximumPriorityOrders` | uint64 | `1` | - | count | setting | Maximum lexicographic priority permutations for fixed-route departure scheduling; one preserves input order. |
| `runtime.reservationRecovery.delayDeparture` | bool | `False` | - | boolean | setting | Permit bounded fixed-step departure delays when recovering a group already at rest. |
| `runtime.reservationRecovery.trackingMargin` | float | `0.05` | - | meters | setting | Extra reserved sphere radius for coordinated controller recovery. |
| `runtime.reservationRecovery.maximumAgents` | uint64 | `64` | - | count | setting | Maximum observations admitted in one atomic recovery. |
| `runtime.reservationRecovery.maximumPoints` | uint64 | `65536` | - | count | setting | Total preview point quota for one coordinated recovery. |
| `pathfinding.reservations.maximumAgents` | uint64 | `1024` | - | count | setting | Maximum simultaneously reserved agents. |
| `pathfinding.reservations.maximumPoints` | uint64 | `65536` | - | count | setting | Maximum retained space-time points. |
| `pathfinding.reservations.delayStepSeconds` | double | `0.05` | - | seconds | setting | Bounded departure-delay scheduling delayStepSeconds. |
| `pathfinding.reservations.maximumDelaySteps` | uint64 | `100` | - | count | setting | Bounded departure-delay scheduling maximumDelaySteps. |
| `pathfinding.congestion.scope` | int32 | `0` | 0 .. 1 | enum | setting | Provider publication (0) or host-invalidated fixed world (1). |
| `pathfinding.congestion.maximumObservations` | uint64 | `4096` | - | count | setting | Maximum active congestion regions. |
| `pathfinding.congestion.halfLifeSeconds` | double | `2` | - | s | setting | Half-life of unrefreshed congestion pressure. |
| `pathfinding.congestion.expirySeconds` | double | `10` | - | s | setting | Expiration of unrefreshed congestion observations. |
| `pathfinding.congestion.blendFactor` | float | `0.25` | - | ratio | setting | EWMA update fraction for repeated observations. |
| `pathfinding.congestion.deadband` | float | `0.05` | - | cost/m | setting | Ignore smaller pressure variations. |
| `pathfinding.congestion.maximumPenalty` | float | `16` | - | cost/m | setting | Maximum pressure per observation. |
| `pathfinding.batch.maximumQueries` | uint64 | `256` | - | count | setting | Maximum admitted path requests in one native batch. |
| `pathfinding.batch.maximumResultBytes` | uint64 | `16777216` | - | bytes | setting | Retained batch payload budget, equally divided among requests; excludes backend scratch. |
| `pathfinding.batch.workerCount` | uint64 | `1` | - | count | setting | Maximum simultaneous native batch queries; callbacks must support concurrency. |
| `pathfinding.search.algorithm` | int32 | `3` | 1 .. 5 | enum | setting | Default global search algorithm (Lazy Theta*). |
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
| `pathfinding.postProcess.maximumCorridorCells` | uint64 | `0` | 0 .. 1000000000 | cells | soft_limit | Selected corridor cell budget; zero preserves legacy extraction. |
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
| `ground.raster.maximumWalkableSlopeDegrees` | float | `45.0` | 0.0 <= x < 90.0 | degrees | setting | Steepest walkable input surface. |
| `ground.agent.height` | float | `2.0` | 1e-06 .. 1000000.0 | world | setting | Baked agent height. |
| `ground.agent.radius` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Baked agent radius. |
| `ground.traversal.maximumClimb` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Maximum continuous ground climb. |
| `ground.traversal.maximumJumpRise` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Maximum generated jump rise. |
| `ground.traversal.maximumJumpDistance` | float | `1.5` | 0.0 .. 1000000.0 | world | setting | Maximum generated jump distance. |
| `ground.traversal.maximumFallDistance` | float | `0.5` | 0.0 .. 1000000.0 | world | setting | Maximum generated fall distance. |
| `ground.polygonization.maximumEdgeLength` | float | `12.0` | 0 .. 1000000.0 | world | setting | Longest simplified polygon edge. |
| `ground.polygonization.maximumEdgeError` | float | `1.3` | 0 .. 1000000.0 | world | setting | Maximum contour simplification error. |
| `ground.polygonization.minimumRegionSize` | int32 | `8` | 0 .. 1000000000 | cells | setting | Minimum retained region size. |
| `ground.polygonization.mergedRegionSize` | int32 | `20` | 0 .. 1000000000 | cells | setting | Region merge threshold. |
| `ground.polygonization.maximumVerticesPerPolygon` | int32 | `6` | 3 .. 6 | vertices | hard_limit | Maximum vertices stored by one ground polygon. |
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
| `ground.streaming.tileSize` | float | `16.0` | 1e-06 .. 1000000.0 | world | setting | Horizontal edge length of one native Ground tile. |
| `ground.streaming.tileBorder` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | Overlap used to preserve cross-tile connectivity. |
| `ground.streaming.coarseCellScale` | float | `2.0` | 1.0 .. 64.0 | ratio | setting | Cell-size multiplier for the first progressive publication. |
| `ground.streaming.maximumTiles` | uint64 | `256` | 1 .. 1000000000 | tiles | soft_limit | Maximum active tile count in one Ground stream. |
| `ground.streaming.maximumInputTriangles` | uint64 | `1000000` | 1 .. 1000000000 | triangles | soft_limit | Maximum triangles in one authoritative Ground snapshot. |
| `ground.streaming.maximumTriangleReferences` | uint64 | `4000000` | 1 .. 1000000000 | references | soft_limit | Maximum triangle references after border duplication. |
| `volume.build.voxelSize` | float | `1.0` | 1e-06 .. 1000000.0 | world | setting | Cubic SVO leaf voxel edge length. |
| `volume.build.obstaclePadding` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Outward geometry dilation before SVO voxelization. |
| `volume.build.maximumVoxelCount` | uint64 | `16777216` | 1 .. 1000000000 | voxels | soft_limit | Maximum represented voxels in one SVO build. |
| `volume.build.maximumDistanceFieldVoxelCount` | uint64 | `1048576` | 0 .. 1000000000 | voxels | soft_limit | Maximum voxels receiving an eagerly propagated clearance field. |
| `volume.build.maximumPropagatedDistance` | float | `8.0` | 1e-06 .. 1000000.0 | world | soft_limit | Clearance propagation clamp. |
| `volume.archive.maximumVoxelCount` | uint64 | `67108864` | 1 .. 1000000000 | voxels | hard_limit | Largest decoded SVO grid accepted from an untrusted archive. |
| `volume.archive.maximumOccupiedVoxelCount` | uint64 | `16777216` | 1 .. 1000000000 | voxels | hard_limit | Largest occupied-voxel list accepted from an untrusted archive. |
| `volume.partition.maximumRegions` | uint64 | `10000` | 1 .. 1000000000 | regions | soft_limit | Maximum partitions emitted by one volume build. |
| `volume.partition.maximumVolumeSize` | float | `250000.0` | 1e-06 .. 1000000000000.0 | world3 | setting | Maximum world-space partition volume before splitting. |
| `volume.partition.maximumSubVolumesPerAxis` | uint64 | `8` | 1 .. 65536 | partitions | hard_limit | Maximum split count on one axis. |
| `volume.partition.maximumParallelBuilds` | uint64 | `4` | 1 .. 65536 | workers | soft_limit | Maximum concurrent SVO partition builds. |
| `volume.query.maximumVisitedVoxels` | uint64 | `100000` | 1 .. 1000000000 | voxels | soft_limit | Default nearest-free traversal budget. |
| `volume.query.maximumEnumeratedVoxels` | uint64 | `10000000` | 1 .. 1000000000 | voxels | soft_limit | Default full-volume enumeration budget. |
| `volume.query.maximumProjectionDistance` | float | `10.0` | 0.0 .. 1000000.0 | world | setting | Default nearest-free projection radius. |
| `volume.query.randomSeed` | uint64 | `4779536700115669333` | - | seed | setting | Stable seed for deterministic spatial sampling; unchanged from the historical native seed. |
| `volume.query.randomAttemptBudget` | uint64 | `4096` | 1 .. 1000000000 | attempts | soft_limit | Default deterministic random-position attempt budget. |
| `volume.query.coneLength` | float | `1.0` | - | m | setting | Historical native cone geometry default. |
| `volume.query.coneHalfAngleRadians` | float | `0.5` | - | rad | setting | Historical native cone geometry default. |
| `volume.query.maximumConeResults` | uint64 | `100000` | 0 .. 1000000000 | hits | soft_limit | Default bounded cone-cast output budget. |
| `observability.debug.maximumRecordedNodes` | uint64 | `100000` | 1 .. 1000000000 | nodes | soft_limit | Default retained query-expansion samples. |
| `observability.debug.maximumPrimitives` | uint64 | `250000` | 1 .. 1000000000 | primitives | soft_limit | Default visualization-frame primitive budget. |
| `engine.body.radius` | float | `0.35` | 0.0 .. 1000000.0 | world | setting | High-level engine agent radius preset. |
| `engine.body.height` | float | `1.8` | 1e-06 .. 1000000.0 | world | setting | High-level engine agent height preset. |
| `engine.motion.maximumSpeed` | float | `4.0` | 1e-06 .. 1000000.0 | world/s | setting | High-level engine speed preset. |
| `engine.motion.maximumAcceleration` | float | `12.0` | 1e-06 .. 1000000.0 | world/s2 | setting | High-level engine acceleration preset. |
| `engine.motion.maximumDeceleration` | float | `16.0` | 1e-06 .. 1000000.0 | world/s2 | setting | High-level engine braking preset. |
| `engine.motion.maximumJerk` | float | `96.0` | 1e-06 .. 1000000.0 | world/s3 | setting | High-level engine jerk preset. |
| `engine.traversal.maximumClimb` | float | `0.6` | 0.0 .. 1000000.0 | world | setting | High-level continuous climb preset. |
| `engine.traversal.maximumJumpRise` | float | `1.25` | 0.0 .. 1000000.0 | world | setting | High-level jump rise preset. |
| `engine.traversal.maximumJumpDistance` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | High-level jump distance preset. |
| `engine.traversal.maximumFallDistance` | float | `3.0` | 0.0 .. 1000000.0 | world | setting | High-level controlled-fall preset. |
| `engine.traversal.maximumGeneratedLinks` | uint64 | `8192` | 1 .. 1000000000 | links | soft_limit | High-level automatic traversal-link budget. |
| `engine.ground.cellSize` | float | `0.25` | 1e-06 .. 1000000.0 | world | setting | High-level ground horizontal resolution. |
| `engine.ground.cellHeight` | float | `0.1` | 1e-06 .. 1000000.0 | world | setting | High-level ground vertical resolution. |
| `engine.ground.maximumWalkableSlopeDegrees` | float | `50.0` | 0.0 .. 89.999 | degrees | setting | High-level walkable slope preset. |
| `engine.ground.maximumTriangles` | uint64 | `4000000` | 1 .. 1000000000 | triangles | soft_limit | High-level ground input triangle budget. |
| `engine.ground.maximumCellCount` | uint64 | `12000000` | 1 .. 1000000000 | cells | soft_limit | High-level ground raster budget. |
| `engine.ground.maximumPathPolygons` | uint64 | `2048` | 1 .. 1000000000 | polygons | soft_limit | High-level ground corridor budget. |
| `engine.ground.maximumStraightPathPoints` | uint64 | `8192` | 2 .. 1000000000 | points | soft_limit | High-level extracted ground path budget. |
| `runtime.agent.height` | float | `1.8` | 0.0 .. 1000000.0 | world | setting | Generic agent height. |
| `runtime.agent.maximumSpeed` | float | `2.0` | 0.0 .. 1000000.0 | world/s | setting | Generic agent speed limit. |
| `runtime.agent.maximumAcceleration` | float | `8.0` | 0.0 .. 1000000.0 | world/s2 | setting | Generic agent acceleration limit. |
| `runtime.agent.maximumDeceleration` | float | `12.0` | 0.0 .. 1000000.0 | world/s2 | setting | Generic agent braking limit. |
| `runtime.agent.maximumJerk` | float | `64.0` | 0.0 .. 1000000.0 | world/s3 | setting | Generic agent jerk limit. |
| `runtime.agent.maximumTurnRateRadians` | float | `3.14159274` | 0.0 .. 1000000.0 | radians/s | setting | Generic agent turn-rate limit. |
| `runtime.controller.maximumPredictionSteps` | uint64 | `32` | 0 .. - | steps | setting | Maximum fixed controller steps in a short support/dynamics forecast; zero disables anticipation. Does not simulate host avoidance or actions. |
| `runtime.controller.predictionMode` | int32 | `0` | 0 .. 1 | enum | setting | Ordinary controller prefix: tracking (0), or finite braking continuation (1). The latter also certifies recovery candidates; it does not imply a complete stop. Driven models support tracking only. |
| `runtime.controller.waypointTolerance` | float | `0.25` | 0.0 .. 1000000.0 | world | setting | Waypoint arrival tolerance. |
| `runtime.controller.arrivalTolerance` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Final arrival radius independent of intermediate waypoints; zero preserves waypointTolerance behavior. |
| `runtime.controller.lookAheadDistance` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | Steering look-ahead distance. |
| `runtime.controller.slowdownDistance` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | Arrival braking distance. |
| `runtime.controller.minimumProgressDistance` | float | `0.1` | 1e-06 .. 1000000.0 | world | setting | Minimum cumulative route-distance improvement that resets the stall timer. |
| `runtime.controller.stallTimeoutSeconds` | float | `1.25` | 1e-06 .. 1000000.0 | seconds | setting | Continuous lack-of-progress duration before a route is reported stalled. |
| `runtime.controller.maximumProgressSampleSeconds` | float | `0.25` | 1e-06 .. 1000000.0 | seconds | setting | Largest uninterrupted observation interval accepted by the progress monitor; longer host pauses reset it. |
| `runtime.studioActions.timeoutSeconds` | float | `600.0` | 0 .. - | seconds | setting | Studio host-action lifecycle deadline, including approach and acknowledgement. Legacy value preserved; passed to the native external registration. |
| `runtime.studioActions.gravityAcceleration` | float | `9.80665` | 0 .. - | distance/second^2 | setting | Positive downward acceleration for Studio Z-up jump/drop synthesis; independent of the optional motion-model medium. |
| `runtime.studioActions.sampleSeconds` | float | `0.008333333333333333` | 0 .. - | seconds | setting | Studio arc/rail body-preflight sampling interval. Playback still samples the native continuous curve at the actual host tick. |
| `runtime.studioActions.maximumActionPoints` | uint64 | `14401` | 0 .. - | points/action-array | soft_limit | Maximum points in each Studio action guide/preflight array, including endpoints. Fewer than two refuses an action; zero does not disable collision checking. |
| `runtime.studioActions.maximumPlanPoints` | uint64 | `64000` | 0 .. - | preview-points/plan | soft_limit | Cumulative retained preflight preview points for one prepared Studio action plan. Excludes native curve storage, transient preparation and global RSS. |
| `runtime.studioActions.upperEdgeClearance` | float | `0.1` | 0 .. - | distance | setting | Studio climb/ladder guide clearance above its upper authored access point; complete body sweep still decides feasibility. |
| `runtime.studioActions.accessProjectionCells` | float | `2.0` | 0 .. - | cells | setting | Maximum authored-access projection distance in units of max(cellSize, cellHeight). Zero requires the exact baked point. This is user permission, not native endpoint uncertainty; legacy two-cell allowance is preserved. |
| `runtime.studioCapabilities.jumpRise` | float | `2.0` | 0 .. - | distance | setting | Default Studio custom jump rise; inherited value preserved. |
| `runtime.studioCapabilities.jumpDistance` | float | `4.0` | 0 .. - | distance | setting | Default Studio custom horizontal jump reach; inherited value preserved. |
| `runtime.studioCapabilities.fallDistance` | float | `4.0` | 0 .. - | distance | setting | Default Studio custom drop height; inherited value preserved. |
| `runtime.studioCapabilities.jumpSpeed` | float | `6.0` | 0 .. - | distance/second | setting | Default positive Studio jump speed; inherited value preserved. |
| `runtime.studioCapabilities.climbHeight` | float | `4.0` | 0 .. - | distance | setting | Default Studio climb height; inherited value preserved. |
| `runtime.studioCapabilities.climbSpeed` | float | `1.5` | 0 .. - | distance/second | setting | Default positive Studio climb speed; inherited value preserved. |
| `runtime.studioCapabilities.ladderSpeed` | float | `2.0` | 0 .. - | distance/second | setting | Default positive Studio ladder speed; inherited value preserved. |
| `runtime.action.timeoutSeconds` | float | `10.0` | 1e-06 .. 1000000.0 | seconds | setting | Action execution timeout, overridable per handler registration; consumed by native update time. |
| `runtime.scheduler.workerCount` | uint64 | `2` | 1 .. 65536 | workers | soft_limit | Default query worker count. |
| `runtime.scheduler.maximumQueuedQueries` | uint64 | `1024` | 1 .. 1000000000 | queries | soft_limit | Queued-query capacity. |
| `runtime.engine.maximumDiagnosticRecords` | uint64 | `4096` | 1 .. 1000000000 | records | soft_limit | Engine diagnostic retention budget. |
| `runtime.engine.maximumCachedPaths` | uint64 | `256` | 0 .. 1000000000 | paths/provider | soft_limit | Default exact-query LRU capacity for each Engine-managed provider. |
| `runtime.engine.maximumCachedPathBytes` | uint64 | `8388608` | 0 .. 1000000000000 | bytes/engine | soft_limit | Retained exact-query cache payload shared by all Engine regions; zero disables caching. Excludes allocator metadata, admission scratch and caller-owned query results. |
| `runtime.engine.maximumRetainedBytes` | uint64 | `536870912` | 0 .. 1000000000000 | bytes/engine | soft_limit | Shared admission for caches, Engine Ground sources, baked meshes/query pools, owned MotionPlan/curve arrays, deduplicated corridors and action executions/rails, including live old owners. Also admits multi-domain/Surface and SVO fine/coarse search/reconstruction scratch before allocation. Zero disallows admission. Ground admission precedes publication, not construction. Excludes constraint objects, graphs, nested query paths/results, World projection/neighbour queries, other provider/build/fitting scratch and allocator metadata; not process RSS. |
| `runtime.engine.localRebuildPriority` | int32 | `100` | -1000000 .. 1000000 | priority | setting | Base priority assigned to local world rebuild jobs. |
| `runtime.engine.nearAgentPriorityBoost` | int32 | `100` | 0 .. 1000000 | priority | setting | Additional rebuild priority when changed geometry is close to an active agent. |
| `runtime.engine.nearAgentDistance` | float | `32.0` | 1e-06 .. 1000000.0 | world | setting | Distance over which local rebuild priority falls from its full agent boost to zero. |
| `runtime.engine.stationaryObstacleSpeed` | float | `0.05` | 0.0 .. 1000000.0 | world/s | setting | Maximum observed obstacle speed considered stationary. |
| `runtime.engine.stationaryObstacleSeconds` | float | `0.75` | 1e-06 .. 1000000.0 | seconds | setting | Continuous stationary duration before temporary navigation integration. |
| `runtime.engine.temporaryObstaclePadding` | float | `0.05` | 0.0 .. 1000000.0 | world | setting | Safety padding around promoted temporary obstacles. |
| `runtime.transition.maximumGap` | float | `0.0` | 0.0 .. 1000000.0 | world | setting | Default automatic provider transition gap. |
| `runtime.transition.endpointInset` | float | `0.05` | 0.0 .. 1000000.0 | world | setting | Transition endpoint inset. |
| `runtime.transition.costPerUnit` | float | `1.0` | 0.0 .. 1000000.0 | cost/world | setting | Distance-based transition cost. |
| `runtime.transition.maximumProviderPairs` | uint64 | `4096` | 1 .. 1000000000 | pairs | soft_limit | Automatic transition pair budget. |
| `runtime.transition.maximumGeneratedTransitions` | uint64 | `4096` | 1 .. 1000000000 | transitions | soft_limit | Automatic transition output budget. |
| `steering.intent.maximumSpeed` | float | `2.0` | 0.0 .. 1000000.0 | world/s | setting | Default maximumSpeed for local steering intent. |
| `steering.intent.stoppingDistance` | float | `0.1` | 0.0 .. 1000000.0 | world | setting | Default stoppingDistance for local steering intent. |
| `steering.intent.slowingDistance` | float | `2.0` | 0.0 .. 1000000.0 | world | setting | Default slowingDistance for local steering intent. |
| `steering.intent.safeDistance` | float | `8.0` | 0.0 .. 1000000.0 | world | setting | Default safeDistance for local steering intent. |
| `steering.intent.predictionSeconds` | float | `1.0` | 0.0 .. 1000000.0 | s | setting | Default predictionSeconds for local steering intent. |
| `steering.intent.orbitRadius` | float | `4.0` | 0.0 .. 1000000.0 | world | setting | Default orbitRadius for local steering intent. |
| `steering.intent.responseSeconds` | float | `1.0` | 0.0 .. 1000000.0 | s | setting | Default responseSeconds for local steering intent. |
| `volume.streaming.maximumLoadedChunks` | uint64 | `256` | - | chunks | setting | Native Volume streaming maximumLoadedChunks; shared host default. |
| `volume.streaming.memoryBudgetBytes` | uint64 | `536870912` | - | bytes | setting | Native Volume streaming memoryBudgetBytes; shared host default. |
| `volume.streaming.maximumConnectionGap` | float | `0.0` | - | world | setting | Native Volume streaming maximumConnectionGap; shared host default. |
| `volume.chunkArchive.maximumVolumes` | uint64 | `1024` | - | count | setting | Native chunkArchive maximumVolumes; shared host default. |
| `volume.chunkArchive.maximumBoundaryVoxels` | uint64 | `1000000` | - | count | setting | Native chunkArchive maximumBoundaryVoxels; shared host default. |
| `volume.chunkArchive.maximumAdjacencyEntries` | uint64 | `4000000` | - | count | setting | Native chunkArchive maximumAdjacencyEntries; shared host default. |
| `volume.worldArchive.maximumArchiveBytes` | uint64 | `2147483648` | - | count | setting | Native worldArchive maximumArchiveBytes; shared host default. |
| `volume.worldArchive.maximumChunks` | uint64 | `65536` | - | count | setting | Native worldArchive maximumChunks; shared host default. |
| `volume.worldArchive.maximumDeltas` | uint64 | `1000000` | - | count | setting | Native worldArchive maximumDeltas; shared host default. |
| `volume.worldArchive.maximumDeltaVoxels` | uint64 | `16000000` | - | count | setting | Native worldArchive maximumDeltaVoxels; shared host default. |
| `volume.chunkBuild.maximumConnectionGap` | float | `0.001` | - | world | setting | Native chunkBuild maximumConnectionGap; shared host default. |
| `volume.chunkBuild.maximumBoundaryVoxelsPerChunk` | uint64 | `1000000` | - | count | setting | Native chunkBuild maximumBoundaryVoxelsPerChunk; shared host default. |
| `volume.chunkBuild.maximumNeighboursPerVoxel` | uint64 | `3` | - | count | setting | Native chunkBuild maximumNeighboursPerVoxel; shared host default. |
| `volume.chunkBuild.workerCount` | uint64 | `0` | - | count | setting | Native chunkBuild workerCount; shared host default. |
| `volume.resolution.maximumRegions` | uint64 | `1024` | - | count | setting | Native resolution maximumRegions; shared host default. |
| `volume.resolution.maximumConnectionGap` | float | `0.001` | - | world | setting | Native resolution maximumConnectionGap; shared host default. |
| `pathfinding.stationaryGround.visibilityPolicy` | int32 | `0` | 0 .. 1 | enum | setting | Stationary guidance visibility: materialized (0, historical default), or deferred edge certification (1, CPU reverse LPA/D* only). Deferred evaluation may use more cumulative search expansions while reducing expensive geometry queries; all output chords still require full certificates. |
| `pathfinding.incremental.maximumNodes` | uint64 | `65536` | 1 .. 1000000000 | count | soft_limit | Maximum retained coarse nodes, checked before snapshot copying. |
| `pathfinding.incremental.maximumPortals` | uint64 | `262144` | 1 .. 1000000000 | count | soft_limit | Maximum retained directed portals, checked before snapshot copying. |
| `pathfinding.incremental.fineGraph` | bool | `False` | - | boolean | setting | Require provider-owned fine graphs in retained Engine routes; unsupported configurations are refused. |
| `pathfinding.incremental.computeBackend` | int32 | `0` | 0 .. 1 | enum | setting | Compute backend: CPU (0) or hardware Vulkan (1); Vulkan requires batch Bellman-Ford and compatible device capabilities. |
| `pathfinding.incremental.algorithm` | int32 | `0` | 0 .. 2 | enum | setting | Field strategy: reverse LPA (0), moving-root D* Lite (1), or complete batch Bellman-Ford (2). |
| `pathfinding.incremental.maximumExpansions` | uint64 | `65536` | 1 .. 1000000000 | count | soft_limit | Maximum expansions per call; batch Bellman-Ford charges all nodes per round; unfinished state is retained. |
| `pathfinding.mapf.maximumAgents` | uint64 | `32` | 1 .. 1000000000 | count | soft_limit | CBS maximumAgents; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumNodes` | uint64 | `65536` | 1 .. 1000000000 | count | soft_limit | CBS maximumNodes; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumPortals` | uint64 | `262144` | 1 .. 1000000000 | count | soft_limit | CBS maximumPortals; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumTimeSteps` | uint64 | `256` | 1 .. 1000000000 | count | soft_limit | CBS maximumTimeSteps; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumHighLevelNodes` | uint64 | `1024` | 1 .. 1000000000 | count | soft_limit | CBS maximumHighLevelNodes; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumLowLevelStates` | uint64 | `65536` | 1 .. 1000000000 | count | soft_limit | CBS maximumLowLevelStates; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumExpansions` | uint64 | `262144` | 1 .. 1000000000 | count | soft_limit | CBS maximumExpansions; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.maximumRetainedSteps` | uint64 | `262144` | 1 .. 1000000000 | count | soft_limit | CBS maximumRetainedSteps; coarse schedules require terrain and execution validation. |
| `pathfinding.mapf.timeStepSeconds` | double | `0.25` | 1e-06 .. 1000000000 | seconds | soft_limit | CBS timeStepSeconds; coarse schedules require terrain and execution validation. |
| `pathfinding.formation.maximumAgents` | uint64 | `128` | - | count | setting | Formation maximumAgents; placement targets need host routing and execution. |
| `pathfinding.formation.maximumSlots` | uint64 | `256` | - | count | setting | Formation maximumSlots; placement targets need host routing and execution. |
| `pathfinding.formation.maximumEvaluations` | uint64 | `1048576` | - | count | setting | Formation maximumEvaluations; placement targets need host routing and execution. |
| `pathfinding.formation.shape` | int32 | `2` | 0 .. 5 | enum | setting | Formation shape; placement targets need host routing and execution. |
| `pathfinding.formation.columns` | uint64 | `4` | - | count | setting | Formation columns; placement targets need host routing and execution. |
| `pathfinding.formation.spacing` | float | `1.5` | - | world | setting | Formation spacing; placement targets need host routing and execution. |
| `pathfinding.formation.corridorWidth` | float | `0` | - | world | setting | Formation corridorWidth; placement targets need host routing and execution. |
| `pathfinding.formation.clearanceMargin` | float | `0.05` | - | world | setting | Formation clearanceMargin; placement targets need host routing and execution. |
| `pathfinding.formation.switchPenalty` | double | `0.25` | - | seconds | setting | Formation switchPenalty; placement targets need host routing and execution. |
| `pathfinding.formation.maximumAssignments` | uint64 | `32` | - | count | setting | Maximum distinct formation matchings, including the initial minimum-cost assignment; evaluations and deadline are shared. |
| `runtime.labPhysics.gravityX` | float | `0` | - | world/s2 | setting | Lab world gravity X, before the user-selected agent gravity factor. Preserves the historical Jolt host default. |
| `runtime.labPhysics.gravityY` | float | `0` | - | world/s2 | setting | Lab world gravity Y in navigation coordinates (Z up). |
| `runtime.labPhysics.gravityZ` | float | `-9.81` | - | world/s2 | setting | Lab world gravity Z; preserves the historical -9.81 host value rather than changing it to the independent motion-model environment default. |
| `runtime.labPhysics.linearDamping` | float | `0.2` | 0 .. - | 1/s | setting | Lab physical agent linear drag; read from the initialized body by the force servo. Preserves the historical host default. |
| `runtime.labPhysics.maximumLinearVelocity` | float | `500` | 0 .. - | world/s | setting | Lab physical agent velocity clamp; preserves the previous Jolt 5.5 body default. Zero caps linear velocity without locking pose or preventing contact position correction; backend admission also requires a finite binary32 square. |
