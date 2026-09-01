package fr.vriege.beyondthestar.platform.minecraft.nativebridge;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.platform.minecraft.contract.FailureDetails;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementRoutePoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshTile;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationBlockedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import fr.vriege.beyondthestar.platform.minecraft.world.MinecraftNavigationCoordinates;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicReference;

public final class NativeGroundNavigationModule implements PlatformModule, AutoCloseable {
    private static final int PRIORITY = 300;
    private static final int MAXIMUM_RECOVERY_ATTEMPTS = 3;
    private static final float COLLISION_SKIN = 0.1F;
    private static final float PREFERRED_WALL_MARGIN = 0.45F;
    private static final float CLEARANCE_WEIGHT = 2.0F;

    private final BeyondTheStars sdk;
    private final NativeMovementModule movement;
    private final LatestTaskExecutor worker = new LatestTaskExecutor("bts-minecraft-navigation");
    private final AtomicReference<Result> completed = new AtomicReference<>();
    private volatile NavigationStatus status = NavigationStatus.idle();
    private PlayerFrame latestFrame;
    private long activeRequest;
    private long requestStartedNanos;
    private WorldVector target;
    private double arrivalTolerance = 0.35;
    private int recoveryAttempts;
    private boolean activeSegmentFinal = true;

    public NativeGroundNavigationModule(BeyondTheStars sdk, NativeMovementModule movement) {
        this.sdk = sdk;
        this.movement = movement;
    }

    public NavigationStatus status() {
        return status;
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationBlockedEvent.class, PRIORITY, this::onBlocked);
        router.subscribe(NavigationCaptureProgressEvent.class, PRIORITY, this::onCaptureProgress);
        router.subscribe(NavigationGeometryEvent.class, PRIORITY, this::onGeometry);
        router.subscribe(NavigationStopEvent.class, PRIORITY, this::onStop);
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
        router.subscribe(NavigationCompletedEvent.class, PRIORITY, this::onCompleted);
        router.subscribe(NavigationFailureEvent.class, PRIORITY, this::onFailure);
    }

    private void onCaptureProgress(NavigationCaptureProgressEvent event, EventPublisher publisher) {
        if (event.requestId() != activeRequest) {
            return;
        }
        int percentage = (int) Math.round(event.progress() * 100.0);
        update(
                publisher,
                event.sequence(),
                NavigationPhase.CAPTURING_WORLD,
                percentage + "% · " + event.triangleCount() + " triangles");
    }

    private void onTarget(NavigationTargetEvent event, EventPublisher publisher) {
        boolean recovering = event.sequence() == activeRequest && target != null && target.equals(event.target());
        cancelPending();
        movement.clear();
        if (!recovering) {
            recoveryAttempts = 0;
        }
        activeRequest = event.sequence();
        requestStartedNanos = System.nanoTime();
        target = event.target();
        arrivalTolerance = event.arrivalTolerance();
        String detail = recovering
                ? "recovering route " + recoveryAttempts + "/" + MAXIMUM_RECOVERY_ATTEMPTS
                : "capturing loaded world";
        update(publisher, event.sequence(), NavigationPhase.CAPTURING_WORLD, detail);
    }

    private void onBlocked(NavigationBlockedEvent event, EventPublisher publisher) {
        if (target == null || event.requestId() != activeRequest) {
            return;
        }
        movement.clear();
        if (recoveryAttempts >= MAXIMUM_RECOVERY_ATTEMPTS) {
            publisher.publish(new NavigationFailureEvent(
                    event.sequence(),
                    "movement-recovery",
                    "stuck after " + recoveryAttempts + " bounded replans · "
                            + String.format(Locale.ROOT, "%.1f remaining", event.remainingDistance())));
            return;
        }
        ++recoveryAttempts;
        publisher.publish(new NavigationTargetEvent(activeRequest, target, arrivalTolerance));
    }

    private void onGeometry(NavigationGeometryEvent event, EventPublisher publisher) {
        if (event.requestId() != activeRequest || latestFrame == null || target == null) {
            return;
        }
        cancelPending();
        PlayerFrame start = latestFrame;
        long request = activeRequest;
        long captureNanos = System.nanoTime() - requestStartedNanos;
        update(
                publisher,
                event.sequence(),
                NavigationPhase.BUILDING_NAVIGATION,
                event.geometry().triangleCount() + " triangles");
        worker.replace(() -> buildAndQuery(request, start, event.geometry(), captureNanos));
    }

    private void buildAndQuery(long request, PlayerFrame start, WorldGeometry geometry, long captureNanos) {
        if (Thread.currentThread().isInterrupted() || request != activeRequest) {
            return;
        }
        long buildStarted = System.nanoTime();
        try {
            float[] worldTriangles = geometry.triangles();
            float[] nativeTriangles = MinecraftNavigationCoordinates.toNavigationTriangleSoup(worldTriangles);
            Bounds3 bounds = new Bounds3(toVec3(geometry.minimum()), toVec3(geometry.maximum()));
            GroundNavigationConfig config = minecraftGroundConfig(start);
            try (NavigationEngine navigation = sdk.createNavigationEngine()) {
                NavigationRegion region = navigation.buildGround(new TriangleMesh(nativeTriangles), bounds, config);
                GroundNavigationInfo info = navigation.groundInfo(region);
                GroundQueryEvidence evidence =
                        GroundQueryEvidence.collect(worldTriangles, start.position(), config, info);
                long queryStarted = System.nanoTime();
                PathQuery query = PathQuery.between(toVec3(start.position()), toVec3(geometry.planningTarget()))
                        .withAgentRadius(config.agentRadius())
                        .withClearance(config.agentRadius() + PREFERRED_WALL_MARGIN, CLEARANCE_WEIGHT)
                        .withSmoothing(4);
                NavigationPath path;
                try (NavigationEngineAgent agent =
                        navigation.createAgent(minecraftAgent(config), MovementControllerConfig.defaults())) {
                    agent.navigate(query);
                    path = agent.route();
                } catch (RuntimeException failure) {
                    if (!Thread.currentThread().isInterrupted() && request == activeRequest) {
                        NavigationQueryDiagnostics diagnostics = evidence.diagnostics(
                                request, start.position(), geometry.planningTarget(), projectionOutcome(failure));
                        FailureDetails details = FailureDetails.from(failure)
                                .withMessage(
                                        diagnosticMessage(failure, info, start.position(), geometry.planningTarget()));
                        publishResult(new Result(
                                request,
                                null,
                                true,
                                diagnostics,
                                captureDebugSnapshot(navigation, region, info, config),
                                details,
                                performance(captureNanos, queryStarted - buildStarted, System.nanoTime() - queryStarted)
                                        + " · "
                                        + info.generatedLinkCount()
                                        + " links"));
                    }
                    return;
                }
                NavigationQueryDiagnostics diagnostics = evidence.diagnostics(
                        request, start.position(), geometry.planningTarget(), NavigationProjectionOutcome.SUCCESS);
                if (Thread.currentThread().isInterrupted() || request != activeRequest) {
                    path.close();
                } else {
                    publishResult(new Result(
                            request,
                            path,
                            geometry.finalTarget(),
                            diagnostics,
                            captureDebugSnapshot(navigation, region, info, config),
                            null,
                            performance(captureNanos, queryStarted - buildStarted, System.nanoTime() - queryStarted)
                                    + " · "
                                    + info.generatedLinkCount()
                                    + " links"));
                }
            }
        } catch (RuntimeException | LinkageError failure) {
            if (!Thread.currentThread().isInterrupted() && request == activeRequest) {
                publishResult(new Result(
                        request,
                        null,
                        true,
                        null,
                        null,
                        FailureDetails.from(failure),
                        performance(captureNanos, System.nanoTime() - buildStarted, 0L)));
            }
        }
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        latestFrame = event.frame();
        Result result = completed.getAndSet(null);
        if (result == null) {
            return;
        }
        if (result.requestId != activeRequest) {
            result.closePath();
            return;
        }
        if (result.debugSnapshot != null) {
            publisher.publish(new NavigationMeshDebugEvent(event.sequence(), result.requestId, result.debugSnapshot));
        }
        if (result.diagnostics != null) {
            publisher.publish(new NavigationQueryDiagnosticsEvent(event.sequence(), result.diagnostics));
        }
        if (result.failure != null) {
            publisher.publish(new NavigationFailureEvent(event.sequence(), "path-query", result.failure));
            return;
        }
        long pointCount = result.path.pointCount();
        activeSegmentFinal = result.finalTarget;
        try (NavigationPath path = result.path) {
            List<MovementRoutePoint> movementRoute =
                    toMovementRoute(path, minecraftGroundConfig(latestFrame).agentRadius());
            List<WorldVector> route =
                    movementRoute.stream().map(MovementRoutePoint::position).toList();
            publisher.publish(new NavigationRouteEvent(event.sequence(), activeRequest, route, activeSegmentFinal));
            List<MovementPlanSegment> executionSegments =
                    movement.setPath(path, activeRequest, movementRoute, latestFrame.movementCapabilities());
            publisher.publish(new NavigationExecutionPlanEvent(event.sequence(), activeRequest, executionSegments));
        } catch (RuntimeException failure) {
            movement.clear();
            publisher.publish(NavigationFailureEvent.fromThrowable(event.sequence(), "movement-plan", failure));
            return;
        }
        update(
                publisher,
                event.sequence(),
                NavigationPhase.FOLLOWING_PATH,
                pointCount + " path points · " + result.performance);
    }

    private void onStop(NavigationStopEvent event, EventPublisher publisher) {
        cancelPending();
        movement.clear();
        activeRequest = 0L;
        target = null;
        recoveryAttempts = 0;
        update(publisher, event.sequence(), NavigationPhase.CANCELLED, "stopped");
    }

    private void onCompleted(NavigationCompletedEvent event, EventPublisher publisher) {
        if (!activeSegmentFinal && target != null) {
            update(publisher, event.sequence(), NavigationPhase.CAPTURING_WORLD, "streaming next corridor segment");
            publisher.publish(new NavigationTargetEvent(activeRequest, target, arrivalTolerance));
            return;
        }
        recoveryAttempts = 0;
        update(publisher, event.sequence(), NavigationPhase.COMPLETED, "goal reached");
    }

    private void onFailure(NavigationFailureEvent event, EventPublisher publisher) {
        update(publisher, event.sequence(), NavigationPhase.FAILED, event.operation() + ": " + event.message());
    }

    private void update(EventPublisher publisher, long sequence, NavigationPhase phase, String detail) {
        status = new NavigationStatus(activeRequest, phase, target, detail);
        publisher.publish(new NavigationStatusEvent(sequence, status));
    }

    private void cancelPending() {
        worker.cancel();
        Result abandoned = completed.getAndSet(null);
        if (abandoned != null) {
            abandoned.closePath();
        }
    }

    private static List<MovementRoutePoint> toMovementRoute(NavigationPath path, float agentRadius) {
        return path.points().stream()
                .map(point -> toMovementRoutePoint(point, agentRadius))
                .toList();
    }

    private static MovementRoutePoint toMovementRoutePoint(PathPoint point, float agentRadius) {
        WorldVector position = new WorldVector(
                point.position().x(), point.position().z(), point.position().y());
        return new MovementRoutePoint(
                position, Math.max(0.0, point.clearance() - agentRadius), Math.max(0.0, point.recommendedSpeed()));
    }

    private void publishResult(Result result) {
        Result replaced = completed.getAndSet(result);
        if (replaced != null) {
            replaced.closePath();
        }
    }

    private static GroundNavigationConfig minecraftGroundConfig(PlayerFrame frame) {
        MovementPhysics physics = MovementPhysics.from(frame.movementCapabilities());
        float maximumClimb = (float) physics.maximumStepHeight();
        float maximumJumpRise = (float) physics.maximumJumpRise();
        float maximumJumpDistance = (float) physics.maximumJumpDistance();
        float maximumFallDistance = (float) physics.maximumFallDistance();
        float agentRadius = (float) frame.collisionEnvelope().radius() + COLLISION_SKIN;
        float agentHeight = (float) frame.collisionEnvelope().height();
        return new GroundNavigationConfig(
                0.25F,
                0.1F,
                50.0F,
                agentHeight,
                agentRadius,
                maximumClimb,
                maximumJumpRise,
                maximumJumpDistance,
                maximumFallDistance,
                12.0F,
                1.3F,
                4,
                12,
                6,
                6.0F,
                1.0F,
                1,
                4_000_000L,
                12_000_000L,
                8_192L,
                2_048L,
                8_192L);
    }

    private static AgentProfile minecraftAgent(GroundNavigationConfig config) {
        return new AgentProfile(
                List.of(NavigationDomains.GROUND),
                List.of(),
                config.agentRadius(),
                config.agentHeight(),
                4.0F,
                12.0F,
                16.0F,
                96.0F,
                (float) (Math.PI * 2.0),
                false);
    }

    private static String diagnosticMessage(
            RuntimeException failure, GroundNavigationInfo info, WorldVector start, WorldVector planningTarget) {
        String message = failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage();
        return message
                + " · "
                + info.polygonCount()
                + " polys, "
                + info.walkableTriangleCount()
                + " walkable tris, "
                + info.generatedLinkCount()
                + " links · query "
                + compact(start)
                + " -> "
                + compact(planningTarget);
    }

    private static NavigationProjectionOutcome projectionOutcome(RuntimeException failure) {
        String message = failure.getMessage();
        if (message != null && message.startsWith("start is outside the ground navmesh projection range")) {
            return NavigationProjectionOutcome.START_REJECTED;
        }
        if (message != null && message.startsWith("goal is outside the ground navmesh projection range")) {
            return NavigationProjectionOutcome.GOAL_REJECTED;
        }
        return NavigationProjectionOutcome.QUERY_FAILED;
    }

    private static String compact(WorldVector value) {
        return String.format(Locale.ROOT, "(%.1f, %.1f, %.1f)", value.x(), value.y(), value.z());
    }

    private static String performance(long captureNanos, long buildNanos, long queryNanos) {
        return String.format(
                Locale.ROOT,
                "capture %.0f ms · build %.0f ms · query %.0f ms",
                captureNanos / 1_000_000.0,
                buildNanos / 1_000_000.0,
                queryNanos / 1_000_000.0);
    }

    private static Vec3 toVec3(WorldVector value) {
        return new Vec3((float) value.x(), (float) value.z(), (float) value.y());
    }

    private static NavigationMeshDebugSnapshot captureDebugSnapshot(
            NavigationEngine navigation,
            NavigationRegion region,
            GroundNavigationInfo info,
            GroundNavigationConfig config) {
        try {
            GroundDebugSnapshot snapshot = navigation.captureGroundDebug(region);
            return new NavigationMeshDebugSnapshot(
                    NavigationMeshQueryState.valueOf(snapshot.queryState().name()),
                    toWorldVector(snapshot.queryStart()),
                    toWorldVector(snapshot.queryGoal()),
                    snapshot.projectedStart().map(NativeGroundNavigationModule::toWorldVector),
                    snapshot.projectedGoal().map(NativeGroundNavigationModule::toWorldVector),
                    snapshot.corridorPolygonCount(),
                    info.generatedLinkCount(),
                    config.maximumGeneratedLinks(),
                    snapshot.tiles().stream()
                            .map(tile -> new NavigationMeshTile(
                                    toWorldVector(tile.bounds().min()),
                                    toWorldVector(tile.bounds().max()),
                                    tile.gridX(),
                                    tile.gridY(),
                                    tile.layer(),
                                    tile.firstPolygon(),
                                    tile.polygonCount()))
                            .toList(),
                    snapshot.polygons().stream()
                            .map(polygon -> new NavigationMeshPolygon(
                                    polygon.vertices().stream()
                                            .map(NativeGroundNavigationModule::toWorldVector)
                                            .toList(),
                                    polygon.reference(),
                                    polygon.area(),
                                    polygon.explored(),
                                    polygon.corridor(),
                                    polygon.start(),
                                    polygon.goal(),
                                    polygon.frontier()))
                            .toList(),
                    snapshot.links().stream()
                            .map(link -> new NavigationMeshLink(
                                    toWorldVector(link.start()),
                                    toWorldVector(link.end()),
                                    link.radius(),
                                    link.identifier(),
                                    link.bidirectional(),
                                    link.corridor(),
                                    link.attachmentKnown(),
                                    link.startAttached(),
                                    link.endAttached()))
                            .toList());
        } catch (RuntimeException failure) {
            return null;
        }
    }

    private static WorldVector toWorldVector(Vec3 value) {
        return new WorldVector(value.x(), value.z(), value.y());
    }

    @Override
    public void close() {
        cancelPending();
        worker.close();
    }

    private record Result(
            long requestId,
            NavigationPath path,
            boolean finalTarget,
            NavigationQueryDiagnostics diagnostics,
            NavigationMeshDebugSnapshot debugSnapshot,
            FailureDetails failure,
            String performance) {
        private void closePath() {
            if (path != null) {
                path.close();
            }
        }
    }
}
