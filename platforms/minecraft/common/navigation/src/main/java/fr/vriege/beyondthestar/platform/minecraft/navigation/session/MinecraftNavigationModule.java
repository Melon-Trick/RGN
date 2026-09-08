package fr.vriege.beyondthestar.platform.minecraft.navigation.session;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.ground.GroundBuildTimings;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.FailureDetails;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationCorridorMesh;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationBlockedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCorridorEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRequestMode;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.navigation.concurrent.LatestTaskExecutor;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics.GroundDebugSnapshotMapper;
import fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics.GroundNavigationEvidence;
import fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics.SelectedCorridorMapper;
import fr.vriege.beyondthestar.platform.minecraft.navigation.following.MinecraftMotionPlanMapper;
import fr.vriege.beyondthestar.platform.minecraft.navigation.following.NativeRouteFollower;
import fr.vriege.beyondthestar.platform.minecraft.navigation.following.PlannedNavigation;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.CancellationException;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.BooleanSupplier;

public final class MinecraftNavigationModule implements PlatformModule, AutoCloseable {
    private static final int PRIORITY = 300;
    private final BeyondTheStars sdk;
    private final NativeRouteFollower movement;
    private final MinecraftNavigationSettings settings;
    private final BooleanSupplier debugSnapshotRequested;
    private final LatestTaskExecutor worker = new LatestTaskExecutor("bts-minecraft-navigation");
    private final AtomicReference<Result> completed = new AtomicReference<>();
    private final AtomicReference<NavigationEngineAgent> activePlanningAgent = new AtomicReference<>();
    private GroundNavigationSession groundSession;
    private volatile NavigationStatus status = NavigationStatus.idle();
    private PlayerFrame latestFrame;
    private volatile long activeRequest;
    private volatile long operationEpoch;
    private long requestStartedNanos;
    private volatile long nativeOperationQueuedNanos;
    private volatile long nativeOperationStartedNanos;
    private volatile NativeOperationStage nativeOperationStage = NativeOperationStage.IDLE;
    private long activeTriangleCount;
    private WorldGeometry pendingGroundGeometry;
    private long pendingGroundCaptureNanos;
    private boolean pendingGroundDebugSnapshot;
    private WorldVector target;
    private double arrivalTolerance = 0.35;
    private int recoveryAttempts;
    private boolean activeSegmentFinal = true;
    private boolean nativeOperationTimedOut;
    private NavigationRequestMode requestMode = NavigationRequestMode.EXECUTE;

    public MinecraftNavigationModule(BeyondTheStars sdk, NativeRouteFollower movement) {
        this(sdk, movement, MinecraftNavigationSettings.defaults(), () -> false);
    }

    public MinecraftNavigationModule(
            BeyondTheStars sdk, NativeRouteFollower movement, MinecraftNavigationSettings settings) {
        this(sdk, movement, settings, () -> false);
    }

    public MinecraftNavigationModule(
            BeyondTheStars sdk,
            NativeRouteFollower movement,
            MinecraftNavigationSettings settings,
            BooleanSupplier debugSnapshotRequested) {
        this.sdk = sdk;
        this.movement = movement;
        this.settings = settings;
        this.debugSnapshotRequested = debugSnapshotRequested;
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
        nativeOperationStartedNanos = 0L;
        nativeOperationQueuedNanos = 0L;
        activeTriangleCount = 0L;
        nativeOperationTimedOut = false;
        nativeOperationStage = NativeOperationStage.IDLE;
        target = event.target();
        arrivalTolerance = event.arrivalTolerance();
        requestMode = event.mode();
        String detail = recovering
                ? "recovering route " + recoveryAttempts + "/"
                        + settings.recovery().maximumAttempts()
                : requestMode == NavigationRequestMode.PREVIEW
                        ? "capturing loaded world for preview"
                        : "capturing loaded world";
        update(publisher, event.sequence(), NavigationPhase.CAPTURING_WORLD, detail);
    }

    private void onBlocked(NavigationBlockedEvent event, EventPublisher publisher) {
        if (requestMode != NavigationRequestMode.EXECUTE || target == null || event.requestId() != activeRequest) {
            return;
        }
        movement.clear();
        if (recoveryAttempts >= settings.recovery().maximumAttempts()) {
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
        movement.clear();
        PlayerFrame start = latestFrame;
        long request = activeRequest;
        long captureNanos = System.nanoTime() - requestStartedNanos;
        activeTriangleCount = event.geometry().triangleCount();
        nativeOperationTimedOut = false;
        boolean captureDebugSnapshot =
                requestMode == NavigationRequestMode.PREVIEW || debugSnapshotRequested.getAsBoolean();
        if (requestMode == NavigationRequestMode.EXECUTE && !start.onGround()) {
            pendingGroundGeometry = event.geometry();
            pendingGroundCaptureNanos = captureNanos;
            pendingGroundDebugSnapshot = captureDebugSnapshot;
            update(
                    publisher,
                    event.sequence(),
                    NavigationPhase.CAPTURING_WORLD,
                    "geometry ready · waiting for ground contact");
            return;
        }
        submitGeometry(
                publisher, event.sequence(), request, start, event.geometry(), captureNanos, captureDebugSnapshot);
    }

    private void submitGeometry(
            EventPublisher publisher,
            long sequence,
            long request,
            PlayerFrame start,
            WorldGeometry geometry,
            long captureNanos,
            boolean captureDebugSnapshot) {
        nativeOperationQueuedNanos = System.nanoTime();
        nativeOperationStartedNanos = 0L;
        nativeOperationStage = NativeOperationStage.QUEUED;
        update(
                publisher,
                sequence,
                NavigationPhase.BUILDING_NAVIGATION,
                geometry.triangleCount() + " triangles · queued");
        long epoch = operationEpoch;
        worker.replace(() -> buildAndQuery(request, start, geometry, captureNanos, captureDebugSnapshot, epoch));
    }

    private void buildAndQuery(
            long request,
            PlayerFrame start,
            WorldGeometry geometry,
            long captureNanos,
            boolean captureDebugSnapshot,
            long epoch) {
        if (epoch != operationEpoch || Thread.currentThread().isInterrupted() || request != activeRequest) {
            return;
        }
        nativeOperationStartedNanos = System.nanoTime();
        nativeOperationStage = NativeOperationStage.PREPARING_GROUND;
        long buildStarted = System.nanoTime();
        try {
            GroundNavigationSession.PreparedGroundRegion prepared =
                    groundSession().prepare(geometry, start, settings);
            GroundNavigationConfig config = prepared.config();
            GroundNavigationInfo info = prepared.info();
            {
                GroundNavigationEvidence evidence =
                        GroundNavigationEvidence.collect(prepared.worldTriangles(), start.position(), config, info);
                long queryStarted = System.nanoTime();
                PathQuery query = MinecraftNavigationProfile.query(start, geometry, config, settings);
                PlannedNavigation planned = null;
                RuntimeException queryFailure = null;
                for (int attempt = 0; attempt < 2; ++attempt) {
                    try {
                        nativeOperationStage = NativeOperationStage.QUERYING;
                        planned = navigate(prepared, query, config);
                        queryFailure = null;
                        break;
                    } catch (RuntimeException failure) {
                        queryFailure = failure;
                        if (attempt != 0 || prepared.streaming().pendingRefinementCount() == 0L) {
                            break;
                        }
                        nativeOperationStage = NativeOperationStage.REFINING_GROUND;
                        prepared = groundSession().prepare(geometry, start, settings);
                        config = prepared.config();
                        info = prepared.info();
                        evidence = GroundNavigationEvidence.collect(
                                prepared.worldTriangles(), start.position(), config, info);
                    }
                }
                if (queryFailure != null) {
                    if (!Thread.currentThread().isInterrupted() && request == activeRequest) {
                        NavigationQueryDiagnostics diagnostics = evidence.diagnostics(
                                request, start.position(), geometry.planningTarget(), projectionOutcome(queryFailure));
                        String performance = performance(
                                        captureNanos,
                                        queryStarted - buildStarted,
                                        System.nanoTime() - queryStarted,
                                        prepared.cacheHit(),
                                        info.timings(),
                                        prepared.streaming())
                                + " · "
                                + info.generatedLinkCount()
                                + " links";
                        FailureDetails details = FailureDetails.from(queryFailure)
                                .withMessage(diagnosticMessage(
                                                queryFailure, info, start.position(), geometry.planningTarget())
                                        + " · "
                                        + performance);
                        publishResult(
                                new Result(
                                        request,
                                        null,
                                        List.of(),
                                        true,
                                        diagnostics,
                                        captureDebugSnapshot
                                                ? GroundDebugSnapshotMapper.capture(
                                                        prepared.navigation(),
                                                        prepared.region(),
                                                        info,
                                                        config,
                                                        prepared.streaming())
                                                : null,
                                        details,
                                        performance,
                                        null),
                                epoch);
                    }
                    return;
                }
                NavigationQueryDiagnostics diagnostics = evidence.diagnostics(
                        request, start.position(), geometry.planningTarget(), NavigationProjectionOutcome.SUCCESS);
                if (Thread.currentThread().isInterrupted() || request != activeRequest) {
                    planned.close();
                } else {
                    List<NavigationCorridorMesh> corridors;
                    MinecraftMotionPlanMapper.Preview preview;
                    try (MotionPlan plan = planned.agent().motionPlan()) {
                        corridors = SelectedCorridorMapper.capture(planned.path());
                        preview = MinecraftMotionPlanMapper.capture(
                                plan, start.movementCapabilities(), settings.preview());
                    } catch (RuntimeException | Error failure) {
                        planned.close();
                        throw failure;
                    }
                    try {
                        publishResult(
                                new Result(
                                        request,
                                        planned,
                                        corridors,
                                        geometry.finalTarget(),
                                        diagnostics,
                                        captureDebugSnapshot
                                                ? GroundDebugSnapshotMapper.capture(
                                                        prepared.navigation(),
                                                        prepared.region(),
                                                        info,
                                                        config,
                                                        prepared.streaming())
                                                : null,
                                        null,
                                        performance(
                                                        captureNanos,
                                                        queryStarted - buildStarted,
                                                        System.nanoTime() - queryStarted,
                                                        prepared.cacheHit(),
                                                        info.timings(),
                                                        prepared.streaming())
                                                + " · "
                                                + info.generatedLinkCount()
                                                + " links",
                                        preview),
                                epoch);
                    } catch (RuntimeException | Error failure) {
                        planned.close();
                        throw failure;
                    }
                }
            }
        } catch (RuntimeException | LinkageError failure) {
            if (!Thread.currentThread().isInterrupted() && request == activeRequest) {
                publishResult(
                        new Result(
                                request,
                                null,
                                List.of(),
                                true,
                                null,
                                null,
                                FailureDetails.from(failure),
                                performance(captureNanos, System.nanoTime() - buildStarted, 0L, false, null),
                                null),
                        epoch);
            }
        } finally {
            if (request == activeRequest && epoch == operationEpoch) {
                nativeOperationStartedNanos = 0L;
                nativeOperationQueuedNanos = 0L;
                nativeOperationStage = NativeOperationStage.IDLE;
            }
        }
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        latestFrame = event.frame();
        if (pendingGroundGeometry != null && latestFrame.onGround() && target != null) {
            WorldGeometry geometry = pendingGroundGeometry;
            long captureNanos = pendingGroundCaptureNanos;
            boolean captureDebugSnapshot = pendingGroundDebugSnapshot;
            pendingGroundGeometry = null;
            pendingGroundCaptureNanos = 0L;
            pendingGroundDebugSnapshot = false;
            submitGeometry(
                    publisher,
                    event.sequence(),
                    activeRequest,
                    latestFrame,
                    geometry,
                    captureNanos,
                    captureDebugSnapshot);
        }
        Result result = completed.getAndSet(null);
        if (result == null) {
            checkNativeOperationTimeout(event, publisher);
            return;
        }
        if (nativeOperationTimedOut) {
            result.close();
            return;
        }
        if (result.requestId != activeRequest) {
            result.close();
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
        long pointCount = result.planned.path().pointCount();
        publisher.publish(new NavigationCorridorEvent(event.sequence(), result.requestId, result.corridors));
        activeSegmentFinal = result.finalTarget;
        try (PlannedNavigation planned = result.planned) {
            publisher.publish(new NavigationRouteEvent(
                    event.sequence(), activeRequest, result.preview.route(), activeSegmentFinal));
            publisher.publish(new NavigationExecutionPlanEvent(
                    event.sequence(), activeRequest, result.preview.segments(), result.preview.truncated()));
            if (requestMode == NavigationRequestMode.PREVIEW) {
                movement.clear();
                update(
                        publisher,
                        event.sequence(),
                        NavigationPhase.COMPLETED,
                        pointCount + " preview points · movement disabled · " + result.performance);
                target = null;
                return;
            }
            NavigationEngineAgent followingAgent = planned.takeAgent();
            try {
                movement.follow(
                        followingAgent,
                        activeRequest,
                        settings.agent().maximumSpeed(),
                        settings.following().waypointTolerance(),
                        settings.groundMesh().cellHeight());
            } catch (RuntimeException | Error failure) {
                followingAgent.close();
                throw failure;
            }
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
        nativeOperationStartedNanos = 0L;
        nativeOperationQueuedNanos = 0L;
        activeTriangleCount = 0L;
        nativeOperationTimedOut = false;
        nativeOperationStage = NativeOperationStage.IDLE;
        requestMode = NavigationRequestMode.EXECUTE;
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

    private void checkNativeOperationTimeout(PlayerFrameEvent event, EventPublisher publisher) {
        if (nativeOperationTimedOut
                || (nativeOperationStartedNanos == 0L && nativeOperationQueuedNanos == 0L)
                || status.phase() != NavigationPhase.BUILDING_NAVIGATION) {
            return;
        }
        long timingOrigin =
                nativeOperationStartedNanos != 0L ? nativeOperationStartedNanos : nativeOperationQueuedNanos;
        long elapsedNanos = System.nanoTime() - timingOrigin;
        long timeoutNanos = (long) (settings.recovery().nativeOperationTimeoutSeconds() * 1_000_000_000.0);
        if (elapsedNanos <= timeoutNanos) {
            return;
        }
        nativeOperationTimedOut = true;
        cancelPending();
        publisher.publish(new NavigationFailureEvent(
                event.sequence(),
                "native-operation-timeout",
                String.format(
                        Locale.ROOT,
                        "native %s did not return within %.1f s for %d captured triangles",
                        nativeOperationStage.label,
                        settings.recovery().nativeOperationTimeoutSeconds(),
                        activeTriangleCount)));
    }

    private void update(EventPublisher publisher, long sequence, NavigationPhase phase, String detail) {
        status = new NavigationStatus(activeRequest, phase, target, detail);
        publisher.publish(new NavigationStatusEvent(sequence, status));
    }

    private void cancelPending() {
        Result abandoned;
        synchronized (completed) {
            ++operationEpoch;
            abandoned = completed.getAndSet(null);
        }
        NavigationEngineAgent planningAgent = activePlanningAgent.get();
        if (planningAgent != null) {
            try {
                planningAgent.cancel();
            } catch (IllegalStateException ignored) {
                // The worker completed and closed the agent between get() and cancel().
            }
        }
        worker.cancel();
        pendingGroundGeometry = null;
        pendingGroundCaptureNanos = 0L;
        pendingGroundDebugSnapshot = false;
        if (abandoned != null) {
            abandoned.close();
        }
    }

    private PlannedNavigation navigate(
            GroundNavigationSession.PreparedGroundRegion prepared, PathQuery query, GroundNavigationConfig config) {
        NavigationEngineAgent agent = prepared.navigation()
                .createAgent(
                        MinecraftNavigationProfile.agent(config, settings),
                        MinecraftNavigationProfile.controller(settings.following()));
        if (!activePlanningAgent.compareAndSet(null, agent)) {
            agent.close();
            throw new IllegalStateException("another native navigation plan is still active");
        }
        try {
            if (Thread.currentThread().isInterrupted()) {
                throw new CancellationException("navigation request superseded before native planning");
            }
            agent.navigate(query);
            return new PlannedNavigation(agent, agent.route());
        } catch (RuntimeException | Error failure) {
            agent.close();
            throw failure;
        } finally {
            activePlanningAgent.compareAndSet(agent, null);
        }
    }

    private void publishResult(Result result, long epoch) {
        Result discarded;
        synchronized (completed) {
            // Request IDs can be reused during recovery. The operation epoch also fences late
            // publications from a cancelled worker, even when its native call ignored interruption.
            discarded =
                    epoch != operationEpoch || result.requestId != activeRequest ? result : completed.getAndSet(result);
        }
        if (discarded != null) {
            discarded.close();
        }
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

    private static String performance(
            long captureNanos, long buildNanos, long queryNanos, boolean cacheHit, GroundBuildTimings timings) {
        return performance(captureNanos, buildNanos, queryNanos, cacheHit, timings, null);
    }

    private static String performance(
            long captureNanos,
            long buildNanos,
            long queryNanos,
            boolean cacheHit,
            GroundBuildTimings timings,
            GroundStreamingUpdate streaming) {
        String summary = String.format(
                Locale.ROOT,
                "capture %.0f ms · build %.0f ms (%s) · query %.0f ms",
                captureNanos / 1_000_000.0,
                buildNanos / 1_000_000.0,
                cacheHit ? "cache hit" : "cache miss",
                queryNanos / 1_000_000.0);
        if (!cacheHit && timings != null) {
            summary += String.format(
                    Locale.ROOT,
                    " · native %.1f ms [geometry %.1f · raster %.1f · regions %.1f · contours %.1f"
                            + " · poly %.1f · detail %.1f · links %.1f · publish %.1f]",
                    milliseconds(timings.total()),
                    milliseconds(timings.geometry()),
                    milliseconds(timings.rasterization()),
                    milliseconds(timings.regions()),
                    milliseconds(timings.contours()),
                    milliseconds(timings.polygonMesh()),
                    milliseconds(timings.detailMesh()),
                    milliseconds(timings.links()),
                    milliseconds(timings.navigationData()));
        }
        if (streaming == null) {
            return summary;
        }
        return summary
                + String.format(
                        Locale.ROOT,
                        " · stream r%d [%d tiles · %d reused · %d rebuilt · %d removed · %d refining"
                                + " · partition %.1f ms · coarse %.1f ms · graph %.1f ms · total %.1f ms]",
                        streaming.revision(),
                        streaming.activeTileCount(),
                        streaming.unchangedTileCount(),
                        streaming.rebuiltTileCount(),
                        streaming.removedTileCount(),
                        streaming.pendingRefinementCount(),
                        milliseconds(streaming.partitionNanoseconds()),
                        milliseconds(streaming.coarseBuildNanoseconds()),
                        milliseconds(streaming.publicationNanoseconds()),
                        milliseconds(streaming.totalNanoseconds()));
    }

    private static double milliseconds(long nanoseconds) {
        return nanoseconds / 1_000_000.0;
    }

    private GroundNavigationSession groundSession() {
        if (groundSession == null) {
            groundSession = new GroundNavigationSession(sdk);
        }
        return groundSession;
    }

    @Override
    public void close() {
        cancelPending();
        worker.close();
        movement.clear();
        Result late = completed.getAndSet(null);
        if (late != null) {
            late.close();
        }
        if (groundSession != null) {
            groundSession.close();
            groundSession = null;
        }
    }

    private record Result(
            long requestId,
            PlannedNavigation planned,
            List<NavigationCorridorMesh> corridors,
            boolean finalTarget,
            NavigationQueryDiagnostics diagnostics,
            NavigationMeshDebugSnapshot debugSnapshot,
            FailureDetails failure,
            String performance,
            MinecraftMotionPlanMapper.Preview preview) {
        private void close() {
            if (planned != null) {
                planned.close();
            }
        }
    }

    private enum NativeOperationStage {
        IDLE("operation"),
        QUEUED("queue wait"),
        PREPARING_GROUND("ground preparation"),
        REFINING_GROUND("ground refinement"),
        QUERYING("path query");

        private final String label;

        NativeOperationStage(String label) {
            this.label = label;
        }
    }
}
