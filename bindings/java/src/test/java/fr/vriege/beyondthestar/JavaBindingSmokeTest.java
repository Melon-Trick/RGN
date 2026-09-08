package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineFrame;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineRequest;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineRequestState;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineStart;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.engine.TemporaryObstacleObservation;
import fr.vriege.beyondthestar.navigation.engine.TemporaryObstacleState;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugPolygon;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugQueryState;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigation;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.movement.MovementCommand;
import fr.vriege.beyondthestar.navigation.movement.MovementController;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementProgressStatus;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.NavigationQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryState;
import fr.vriege.beyondthestar.navigation.query.policy.PathHeuristic;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.SearchPolicy;
import fr.vriege.beyondthestar.navigation.scheduler.NavigationScheduler;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerStats;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanConfig;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus;
import fr.vriege.beyondthestar.navigation.trajectory.NavigationTrajectory;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryFittingStatus;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryInfo;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectorySample;
import fr.vriege.beyondthestar.navigation.world.NavigationSnapshot;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.navigation.world.NavigationWorld;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import fr.vriege.beyondthestar.runtime.NativeVersion;
import java.time.Duration;
import java.util.List;

/** Dependency-free end-to-end contract test executed against the real shared library. */
public final class JavaBindingSmokeTest {
    private JavaBindingSmokeTest() {}

    public static void main(String[] arguments) {
        run();
        System.out.println("BeyondTheStars Java binding smoke test passed");
    }

    public static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        require(sdk.version().abiMajor() == 1, "unexpected ABI major");
        require(sdk.version().abiMinor() >= 16, "ABI 1.16 or newer is required");
        require(
                sdk.version().capabilities().contains(NativeVersion.Capability.ASYNC_QUERIES),
                "asynchronous queries must be available");
        require(
                sdk.version().capabilities().contains(NativeVersion.Capability.ENGINE),
                "high-level navigation engine must be available");
        boolean groundNavigationAvailable =
                sdk.version().capabilities().contains(NativeVersion.Capability.GROUND_NAVIGATION);
        boolean groundDebugAvailable = sdk.version().capabilities().contains(NativeVersion.Capability.GROUND_DEBUG);
        require(
                groundNavigationAvailable == groundDebugAvailable,
                "ground navigation and ground debug capabilities must be exposed together");
        require(
                groundNavigationAvailable
                        == sdk.version().capabilities().contains(NativeVersion.Capability.GROUND_STREAMING),
                "ground navigation and persistent streaming capabilities must be exposed together");

        Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(4.0F, 4.0F, 4.0F));
        PathQuery request = PathQuery.between(new Vec3(0.5F, 0.5F, 0.5F), new Vec3(3.5F, 3.5F, 3.5F))
                .withClearance(0.25F, 0.1F)
                .withSmoothing(2);

        try (NavigationVolume volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1.0F));
                NavigationPath path = volume.findPath(request);
                NavigationTrajectory trajectory = volume.createTrajectory(path, TrajectoryConfig.defaults());
                MovementController controller =
                        sdk.createMovementController(AgentProfile.defaults(), MovementControllerConfig.defaults());
                NavigationWorld world = sdk.createWorld();
                NavigationEngine engine = sdk.createNavigationEngine()) {
            require(volume.id() != 0L, "volume id must be allocated");
            List<VoxelCoordinate> replacement = List.of(new VoxelCoordinate(1, 1, 1), new VoxelCoordinate(2, 2, 2));
            require(volume.replaceOccupied(bounds, replacement) == 2L, "batch replacement must report changed cells");
            require(
                    volume.replaceOccupied(bounds, replacement) == 0L,
                    "identical batch replacement must be idempotent");
            require(volume.replaceOccupied(bounds, List.of()) == 2L, "empty replacement must clear its complete area");
            NativeException duplicateReplacement = expectNativeFailure(() -> volume.replaceOccupied(
                    bounds, List.of(new VoxelCoordinate(1, 1, 1), new VoxelCoordinate(1, 1, 1))));
            require(
                    duplicateReplacement.status() == NativeStatus.INVALID_ARGUMENT,
                    "duplicate batch coordinates must be rejected");
            volume.setOccupied(0, 3, 0, true);
            volume.setOccupied(0, 3, 0, false);
            require(path.pointCount() >= 2L, "path must contain at least two points");
            require(path.points().size() == path.pointCount(), "point list must be complete");
            require(path.info().length() > 0.0F, "path length must be positive");
            verifySearchAlgorithms(volume);

            NavigationRegion engineRegion = engine.addVolume(volume);
            NavigationRegion builtVolumeRegion =
                    engine.buildVolume(new TriangleMesh(new float[0]), VolumeConfig.defaults(bounds, 1.0F));
            require(
                    builtVolumeRegion.domain() == NavigationDomains.VOLUME,
                    "engine volume builder must expose an SVO provider region");
            AgentProfile volumeAgent = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
            NavigationEngineConfig defaults = NavigationEngineConfig.defaults();
            NavigationEngineConfig noCache = new NavigationEngineConfig(
                    defaults.maximumDiagnosticRecords(),
                    defaults.workerCount(),
                    defaults.maximumQueuedJobs(),
                    defaults.maximumCachedPaths(),
                    0L,
                    defaults.maximumRetainedBytes(),
                    defaults.localRebuildPriority(),
                    defaults.nearAgentPriorityBoost(),
                    defaults.nearAgentDistance(),
                    defaults.stationaryObstacleSpeed(),
                    defaults.stationaryObstacleSeconds(),
                    defaults.temporaryObstaclePadding());
            try (NavigationEngine uncached = sdk.createNavigationEngine(noCache)) {
                uncached.addVolume(volume);
                try (NavigationEngineAgent uncachedAgent =
                        uncached.createAgent(volumeAgent, MovementControllerConfig.defaults())) {
                    uncachedAgent.navigate(request.start(), request.goal());
                    require(
                            uncached.runtimeStats().cachedPaths() == 0L
                                    && uncached.runtimeStats().cacheRetainedBytes() == 0L,
                            "Java zero-byte cache policy must disable native retention");
                }
            }
            try (NavigationEngineAgent engineAgent =
                    engine.createAgent(volumeAgent, MovementControllerConfig.defaults())) {
                NavigationEngineStart engineStart = engineAgent.navigate(request.start(), request.goal());
                require(engineStart.requestId() != 0L, "engine request id must be allocated");
                try (NavigationPath engineRoute = engineAgent.route()) {
                    require(engineRoute.pointCount() >= 2L, "engine must expose its assembled route");
                }
                try (var motion = engineAgent.motionPlan();
                        var source = motion.sourcePath()) {
                    require(
                            motion.info().status()
                                    == fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus
                                            .CERTIFIED_PROVIDER,
                            "Volume motion must be certified by its provider, not labelled as Ground: "
                                    + motion.info().status());
                    require(source.pointCount() >= 2L, "a certified motion plan must retain its original route");
                    require(
                            motion.diagnostics().constraintStamp().orElseThrow().domain() == NavigationDomains.VOLUME,
                            "Volume certification must retain its domain through C/Java diagnostics");
                }
                NavigationEngineFrame engineFrame =
                        engineAgent.update(MovementState.stationaryAt(request.start()), 0.1F);
                require(engineFrame.movement().valid(), "engine must emit a valid movement command");
                require(
                        engineFrame.progress().status() == MovementProgressStatus.PROGRESSING,
                        "engine frame must expose its controller's native progress");
                try (NavigationEngineRequest asynchronous =
                        engineAgent.navigateAsync(request.start(), request.goal())) {
                    require(asynchronous.await(Duration.ofSeconds(2)), "Engine async request must complete");
                    require(
                            asynchronous.state() == NavigationEngineRequestState.SUCCEEDED
                                    && asynchronous.result().requestId() != 0L,
                            "Engine async result must remain observable through the ABI");
                }
                require(
                        engineAgent
                                        .navigateThrough(
                                                request.start(), List.of(new Vec3(1.5F, 1.5F, 1.5F), request.goal()))
                                        .requestId()
                                != 0L,
                        "Engine ordered waypoints must be public in Java");
                engineAgent.appendDestination(new Vec3(3.0F, 3.0F, 3.0F));
                require(
                        engine.runtimeStats().cacheRetainedBytes() > 0L,
                        "retained cache byte accounting must be exposed through the native ABI");
                engine.notifyChanged(bounds);
                require(engine.runtimeStats().localInvalidations() > 0L, "Engine invalidation must be observable");
                TemporaryObstacleObservation obstacle = new TemporaryObstacleObservation(
                        1L, new Bounds3(new Vec3(1.0F, 1.0F, 1.0F), new Vec3(2.0F, 2.0F, 2.0F)), 0.0F, 1.0F, true);
                require(
                        engine.observeTemporaryObstacle(obstacle) == TemporaryObstacleState.INTEGRATED,
                        "stationary obstacles must be integrated by native policy");
                engine.removeTemporaryObstacle(obstacle.id());
                engineAgent.cancel();
                long replansBefore = engine.runtimeStats().automaticRepaths();
                engine.notifyChanged(bounds);
                require(
                        engineAgent
                                                .update(MovementState.stationaryAt(request.start()), 0.1F)
                                                .state()
                                        == NavigationEngineAgentState.CANCELLED
                                && engineAgent
                                                .update(MovementState.stationaryAt(request.start()), 0.1F)
                                                .state()
                                        == NavigationEngineAgentState.CANCELLED
                                && engine.runtimeStats().automaticRepaths() == replansBefore,
                        "C/Java cancellation must discard waypoints and survive later world invalidation");
                require(
                        engineAgent.navigate(request.start(), request.goal()).requestId() != 0L,
                        "an explicit new navigation must remain possible after cancellation");
            }
            engine.removeRegion(engineRegion);
            engine.removeRegion(builtVolumeRegion);

            NativeException invalidVoxel = expectNativeFailure(() -> volume.setOccupied(-1, 0, 0, true));
            require(
                    invalidVoxel.status() == NativeStatus.INVALID_ARGUMENT,
                    "out-of-volume mutation must report INVALID_ARGUMENT");
            require(invalidVoxel.getMessage().contains("outside"), "native diagnostic message must cross the ABI");
            NativeException invalidPoint = expectNativeFailure(() -> path.point(path.pointCount()));
            require(
                    invalidPoint.status() == NativeStatus.INVALID_ARGUMENT,
                    "out-of-range path access must report INVALID_ARGUMENT");

            BeyondTheStars secondSdk = BeyondTheStars.load(sdk.nativeLibrary());
            try (NavigationWorld foreignWorld = secondSdk.createWorld();
                    NavigationEngine foreignEngine = secondSdk.createNavigationEngine()) {
                expectFailure(IllegalArgumentException.class, () -> foreignWorld.addVolume(volume));
                expectFailure(IllegalArgumentException.class, () -> foreignEngine.removeRegion(engineRegion));
            }

            TrajectoryInfo trajectoryInfo = trajectory.info();
            for (float invalidDistance :
                    new float[] {-1.0F, Float.NaN, Float.POSITIVE_INFINITY, Float.NEGATIVE_INFINITY}) {
                expectFailure(IllegalArgumentException.class, () -> trajectory.sample(invalidDistance));
            }
            require(trajectoryInfo.length() > 0.0F, "trajectory length must be positive");
            TrajectorySample midpoint = trajectory.sample(trajectoryInfo.length() * 0.5F);
            require(midpoint.normalizedDistance() > 0.0F, "trajectory midpoint must advance");

            controller.setPath(path);
            MovementCommand command = controller.update(MovementState.stationaryAt(request.start()), 0.1F);
            require(command.valid(), "movement command must be valid");
            require(command.desiredSpeed() >= 0.0F, "desired speed cannot be negative");
            require(
                    controller.progress().status() == MovementProgressStatus.PROGRESSING,
                    "a freshly updated controller must expose native progress");
            controller.clear();
            controller.setTrajectory(path, volume, TrajectoryConfig.defaults());
            require(
                    controller
                            .update(MovementState.stationaryAt(request.start()), 0.1F)
                            .valid(),
                    "trajectory movement command must be valid");

            world.addVolume(volume);
            try (NavigationSnapshot snapshot = world.captureSnapshot();
                    NavigationPath snapshotPath = snapshot.findPath(request);
                    NavigationScheduler scheduler = sdk.createScheduler(new SchedulerConfig(1, 16));
                    NavigationQuery query = scheduler.submit(
                            snapshot, new AsyncPathQuery(request, 10, Duration.ofSeconds(1), Duration.ofSeconds(1)))) {
                world.removeVolume(volume.id());
                require(snapshot.info().volumeCount() == 1L, "snapshot must contain one volume");
                require(snapshotPath.pointCount() >= 2L, "snapshot path must be usable");
                require(query.id() != 0L, "query id must be allocated");
                require(query.await(Duration.ofSeconds(2)), "query did not complete in time");
                require(query.state() == QueryState.SUCCEEDED, "query must succeed");
                try (NavigationPath asynchronousPath = query.result()) {
                    require(asynchronousPath.pointCount() >= 2L, "asynchronous path must be usable");
                }
                SchedulerStats stats = scheduler.stats();
                require(stats.submitted() == 1L, "scheduler submission counter must advance");
                require(stats.completed() == 1L, "scheduler completion counter must advance");

                try (NavigationQuery cancellable = scheduler.submit(snapshot, AsyncPathQuery.of(request))) {
                    boolean accepted = cancellable.cancel();
                    require(
                            cancellable.await(Duration.ofSeconds(2)),
                            "cancelled/racing query did not reach a terminal state");
                    if (accepted) {
                        require(
                                cancellable.state() == QueryState.CANCELLED
                                        || cancellable.state() == QueryState.SUCCEEDED,
                                "accepted cancellation must cancel or lose a completion race");
                    } else {
                        require(
                                cancellable.state() == QueryState.SUCCEEDED,
                                "non-cancellable query must already have succeeded");
                    }
                }
            }
        }

        if (groundNavigationAvailable) {
            verifyGroundNavigation(sdk);
        }

        NavigationVolume closed = sdk.createVolume(VolumeConfig.defaults(bounds, 1.0F));
        closed.close();
        closed.close();
        try {
            closed.id();
            throw new AssertionError("closed handles must reject use");
        } catch (IllegalStateException expected) {
            // Expected: close is idempotent, while subsequent native access is rejected.
        }
    }

    private static void verifyGroundNavigation(BeyondTheStars sdk) {
        TriangleMesh groundGeometry = new TriangleMesh(new float[] {
            -4.0F, -4.0F, 0.0F, 4.0F, 4.0F, 0.0F, -4.0F, 4.0F, 0.0F, -4.0F, -4.0F, 0.0F, 4.0F, -4.0F, 0.0F, 4.0F, 4.0F,
            0.0F
        });
        Bounds3 groundBounds = new Bounds3(new Vec3(-4.0F, -4.0F, -1.0F), new Vec3(4.0F, 4.0F, 2.0F));
        try (GroundNavigation ground =
                        sdk.createGroundNavigation(groundGeometry, groundBounds, GroundNavigationConfig.defaults());
                NavigationPath groundPath =
                        ground.findPath(PathQuery.between(new Vec3(-3.0F, -3.0F, 0.0F), new Vec3(3.0F, 3.0F, 0.0F)))) {
            GroundNavigationInfo info = ground.info();
            require(info.triangleCount() == 2L, "ground mesh must retain triangle count");
            require(info.walkableTriangleCount() == 2L, "ground mesh must classify its floor");
            require(info.polygonCount() > 0L, "ground mesh must contain polygons");
            require(groundPath.pointCount() >= 2L, "ground query must produce a path");
            GroundDebugSnapshot debug = ground.debugSnapshot();
            require(debug.queryState() == GroundDebugQueryState.SUCCESS, "ground debug must retain query success");
            require(!debug.tiles().isEmpty(), "ground debug must expose tiles");
            require(!debug.polygons().isEmpty(), "ground debug must expose polygons");
            require(
                    debug.polygons().stream().anyMatch(GroundDebugPolygon::corridor),
                    "ground debug must annotate the final corridor");
        }

        try (NavigationEngine engine = sdk.createNavigationEngine()) {
            NavigationRegion region = engine.geometry().ground(groundGeometry, groundBounds);
            GroundNavigationInfo info = engine.groundInfo(region);
            require(info.polygonCount() > 0L, "engine ground region must expose build statistics");
            MotionPlanConfig limitedCorridor = MotionPlanConfig.defaults().withMaximumCorridorTriangles(1);
            TrajectoryConfig fitting = TrajectoryConfig.defaults();
            MotionPlanConfig limitedSamples = MotionPlanConfig.defaults()
                    .withFitting(new TrajectoryConfig(
                            fitting.agentRadius(),
                            fitting.tangentScale(),
                            fitting.maximumChordLength(),
                            fitting.maximumCurveDeviation(),
                            2,
                            fitting.maximumRepairIterations()));
            MotionPlanConfig[] policies = {limitedCorridor, limitedSamples};
            MotionPlanStatus[] expected = {MotionPlanStatus.INVALID_CORRIDOR, MotionPlanStatus.FITTING_FAILED};
            for (int index = 0; index < policies.length; index++) {
                try (NavigationEngineAgent limited = engine.createAgent(
                        AgentProfile.defaults(),
                        MovementControllerConfig.defaults().withMotionPlan(policies[index]))) {
                    if (index == 0) {
                        NativeException rejected =
                                expectNativeFailure(() -> limited.navigate(new Vec3(-3, -3, 0), new Vec3(3, 3, 0)));
                        require(
                                rejected.status() == NativeStatus.NO_PATH
                                        && limited.status().pathStatus() == NativeStatus.INVALID_ARGUMENT
                                        && !limited.status().movement().valid(),
                                "a corridor that cannot be validated must not start execution");
                    } else {
                        limited.navigate(new Vec3(-3, -3, 0), new Vec3(3, 3, 0));
                    }
                    try (MotionPlan plan = limited.motionPlan();
                            NavigationPath source = plan.sourcePath()) {
                        require(
                                plan.info().status() == expected[index],
                                "Java motion limits must affect native certification, not just Java records");
                        require(source.pointCount() >= 2, "a certification budget must not erase the route");
                        var diagnostics = plan.diagnostics();
                        require(
                                diagnostics.fittingStatus()
                                        == (index == 0
                                                ? TrajectoryFittingStatus.NOT_ATTEMPTED
                                                : TrajectoryFittingStatus.SAMPLE_BUDGET_EXCEEDED),
                                "binding must distinguish a prerequisite rejection from an actual fitter failure");
                        require(
                                diagnostics.constraintStamp().isPresent() == (index == 1),
                                "only an attempted fit may expose a constraint identity");
                        NativeException fallback = expectNativeFailure(() -> plan.sample(0));
                        require(fallback.status() == NativeStatus.NOT_READY, "fallback must not expose a fake curve");
                    }
                }
            }
            try (NavigationEngineAgent walking =
                    engine.createAgent(AgentProfile.defaults(), MovementControllerConfig.defaults())) {
                walking.navigate(new Vec3(-3, -3, 0), new Vec3(3, 3, 0));
                var plan = walking.motionPlan();
                try (plan) {
                    for (float invalidDistance :
                            new float[] {-1.0F, Float.NaN, Float.POSITIVE_INFINITY, Float.NEGATIVE_INFINITY}) {
                        expectFailure(IllegalArgumentException.class, () -> plan.sample(invalidDistance));
                    }
                    require(
                            plan.info().status()
                                    == fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus.CERTIFIED_GROUND,
                            "Java must expose the Engine's actual certified Ground curve");
                    require(Float.isFinite(plan.sample(0).position().z()), "certified plan must expose valid samples");
                    var diagnostics = plan.diagnostics();
                    require(
                            diagnostics.fittingStatus() == TrajectoryFittingStatus.SUCCESS
                                    && diagnostics
                                                    .constraintStamp()
                                                    .orElseThrow()
                                                    .domain()
                                            == fr.vriege.beyondthestar.navigation.NavigationDomains.GROUND,
                            "a certified Ground curve must expose its real domain-neutral constraint identity");
                    walking.cancel();
                    require(
                            plan.diagnostics().equals(diagnostics),
                            "captured diagnostics must survive cancellation unchanged");
                    require(
                            Float.isFinite(plan.sample(plan.info().curve().length())
                                    .position()
                                    .z()),
                            "captured plans must outlive native controller cancellation");
                    try (NavigationPath original = plan.sourcePath()) {
                        require(original.pointCount() >= 2, "captured plan must preserve its original route");
                    }
                }
                expectFailure(IllegalStateException.class, plan::info);
                expectFailure(IllegalStateException.class, plan::diagnostics);
                expectFailure(IllegalStateException.class, () -> plan.sample(0));
                expectFailure(IllegalStateException.class, plan::sourcePath);
                plan.close();
                require(plan.isClosed(), "closing a captured plan twice must remain safe");
            }
            require(
                    !engine.captureGroundDebug(region).polygons().isEmpty(),
                    "engine ground region must expose renderable polygons");
            long link = engine.links()
                    .between(region, region)
                    .at(new Vec3(-3.0F, -3.0F, 0.0F), new Vec3(3.0F, 3.0F, 0.0F))
                    .action("test.transition")
                    .add();
            require(link > 0L, "engine link facade must expose the native transition identifier");
            engine.removeRegion(region);
        }

        MotionPlan detached;
        try (NavigationEngine engine = sdk.createNavigationEngine();
                NavigationEngineAgent walking =
                        engine.createAgent(AgentProfile.defaults(), MovementControllerConfig.defaults())) {
            engine.geometry().ground(groundGeometry, groundBounds);
            walking.navigate(new Vec3(-3, -3, 0), new Vec3(3, 3, 0));
            detached = walking.motionPlan();
        }
        try (detached;
                NavigationPath original = detached.sourcePath()) {
            require(original.pointCount() >= 2, "captured source path must survive Engine destruction");
            require(
                    detached.diagnostics().fittingStatus() == TrajectoryFittingStatus.SUCCESS,
                    "captured diagnostics must survive Engine and provider destruction");
            require(
                    Float.isFinite(detached.sample(0).position().z()),
                    "captured curve must survive Engine and provider destruction");
        }
    }

    private static void verifySearchAlgorithms(NavigationVolume volume) {
        PathQuery base = PathQuery.between(new Vec3(0.5F, 0.5F, 0.5F), new Vec3(3.5F, 0.5F, 0.5F));
        for (SearchAlgorithm algorithm : SearchAlgorithm.values()) {
            PathQuery query = new PathQuery(
                    base.start(),
                    base.goal(),
                    base.agentRadius(),
                    algorithm,
                    base.maximumExpandedNodes(),
                    base.preferredClearance(),
                    base.clearanceWeight(),
                    base.maximumInterVolumeGap(),
                    base.allowPartial(),
                    base.smoothingSubdivisions(),
                    base.initialDirection(),
                    base.minimumTurningRadius(),
                    base.maximumTurnRadiansPerStep(),
                    base.maximumPitchRadians(),
                    base.allowReverse());
            try (NavigationPath candidate = volume.findPath(query)) {
                require(candidate.pointCount() >= 2L, algorithm + " must produce a path in an empty volume");
            }
        }
        PathPolicy defaults = base.policy();
        PathPolicy axisPolicy = new PathPolicy(
                new SearchPolicy(PathHeuristic.MANHATTAN, 1.0F, 6),
                defaults.traversal(),
                defaults.postProcessing(),
                defaults.trajectory(),
                defaults.hierarchy(),
                defaults.kinematic());
        try (NavigationPath candidate = volume.findPath(base.withPolicy(axisPolicy))) {
            require(candidate.pointCount() >= 2L, "configured search policy must reach the native query");
        }
    }

    private static NativeException expectNativeFailure(ThrowingRunnable operation) {
        try {
            operation.run();
        } catch (NativeException exception) {
            return exception;
        }
        throw new AssertionError("expected NativeException");
    }

    private static void expectFailure(Class<? extends Throwable> type, ThrowingRunnable operation) {
        try {
            operation.run();
        } catch (Throwable throwable) {
            if (type.isInstance(throwable)) {
                return;
            }
            throw new AssertionError("unexpected exception type", throwable);
        }
        throw new AssertionError("expected " + type.getSimpleName());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }

    @FunctionalInterface
    private interface ThrowingRunnable {
        void run();
    }
}
