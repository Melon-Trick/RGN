package fr.vriege.beyondthestar.platform.minecraft.diagnostics.report;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.FailureDetails;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationFailureReport;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.sink.FailureReportSink;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationBlockedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureReportPublishedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.io.IOException;
import java.time.Clock;
import java.time.Instant;
import java.time.ZoneOffset;
import java.time.format.DateTimeFormatter;
import java.util.List;
import java.util.Map;
import java.util.Objects;

/** Collects cross-layer navigation evidence and persists one report per terminal failure. */
public final class NavigationFailureReporter implements PlatformModule {
    private static final int PRIORITY = -500;
    private static final DateTimeFormatter ID_TIME =
            DateTimeFormatter.ofPattern("yyyyMMdd-HHmmss.SSS").withZone(ZoneOffset.UTC);

    private final FailureReportSink sink;
    private final Map<String, String> environment;
    private final Clock clock;
    private final MinecraftNavigationSettings settings;

    private PlayerFrame playerFrame;
    private NavigationQueryDiagnostics queryDiagnostics;
    private NavigationMeshDebugSnapshot navigationMesh;
    private List<WorldVector> route = List.of();
    private List<MovementPlanSegment> executionPlan = List.of();
    private boolean executionPlanTruncated;
    private MovementGuidance guidance;
    private MovementActuation actuation = MovementActuation.idle();
    private MovementKeyChord keyChord = MovementKeyChord.idle();
    private NavigationBlockedEvent blockage;
    private WorldGeometry geometry;
    private WorldVector requestedTarget;
    private double arrivalTolerance;
    private NavigationFailureEvent announcedFailure;
    private String lastFailureFingerprint = "";
    private long reportCounter;

    public NavigationFailureReporter(FailureReportSink sink, Map<String, String> environment) {
        this(sink, environment, Clock.systemUTC(), MinecraftNavigationSettings.defaults());
    }

    public NavigationFailureReporter(FailureReportSink sink, Map<String, String> environment, Clock clock) {
        this(sink, environment, clock, MinecraftNavigationSettings.defaults());
    }

    public NavigationFailureReporter(
            FailureReportSink sink, Map<String, String> environment, MinecraftNavigationSettings settings) {
        this(sink, environment, Clock.systemUTC(), settings);
    }

    public NavigationFailureReporter(
            FailureReportSink sink,
            Map<String, String> environment,
            Clock clock,
            MinecraftNavigationSettings settings) {
        this.sink = Objects.requireNonNull(sink, "sink");
        this.environment = Map.copyOf(Objects.requireNonNull(environment, "environment"));
        this.clock = Objects.requireNonNull(clock, "clock");
        this.settings = Objects.requireNonNull(settings, "settings");
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(PlayerFrameEvent.class, PRIORITY, (event, publisher) -> playerFrame = event.frame());
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationGeometryEvent.class, PRIORITY, this::onGeometry);
        router.subscribe(NavigationQueryDiagnosticsEvent.class, PRIORITY, this::onDiagnostics);
        router.subscribe(
                NavigationMeshDebugEvent.class, PRIORITY, (event, publisher) -> navigationMesh = event.snapshot());
        router.subscribe(NavigationRouteEvent.class, PRIORITY, (event, publisher) -> route = event.points());
        router.subscribe(NavigationExecutionPlanEvent.class, PRIORITY, (event, publisher) -> {
            executionPlan = event.segments();
            executionPlanTruncated = event.truncated();
        });
        router.subscribe(MovementGuidanceEvent.class, PRIORITY, (event, publisher) -> guidance = event.guidance());
        router.subscribe(MovementActuationEvent.class, PRIORITY, (event, publisher) -> actuation = event.actuation());
        router.subscribe(MovementKeyChordEvent.class, PRIORITY, (event, publisher) -> keyChord = event.chord());
        router.subscribe(NavigationBlockedEvent.class, PRIORITY, (event, publisher) -> blockage = event);
        router.subscribe(NavigationFailureEvent.class, PRIORITY, (event, publisher) -> announcedFailure = event);
        router.subscribe(NavigationStatusEvent.class, PRIORITY, this::onStatus);
        router.subscribe(NavigationCompletedEvent.class, PRIORITY, (event, publisher) -> resetAttempt());
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> resetAttempt());
    }

    private void onDiagnostics(NavigationQueryDiagnosticsEvent event, EventPublisher publisher) {
        queryDiagnostics = event.diagnostics();
    }

    private void onTarget(NavigationTargetEvent event, EventPublisher publisher) {
        resetAttempt();
        requestedTarget = event.target();
        arrivalTolerance = event.arrivalTolerance();
    }

    private void onGeometry(NavigationGeometryEvent event, EventPublisher publisher) {
        geometry = event.geometry();
    }

    private void onStatus(NavigationStatusEvent event, EventPublisher publisher) {
        if (event.status().phase() != NavigationPhase.FAILED) {
            lastFailureFingerprint = "";
            return;
        }
        String fingerprint =
                event.status().requestId() + "\u0000" + event.status().detail();
        if (fingerprint.equals(lastFailureFingerprint)) {
            return;
        }
        lastFailureFingerprint = fingerprint;

        NavigationFailureEvent cause =
                announcedFailure != null && announcedFailure.sequence() == event.sequence() ? announcedFailure : null;
        String operation = cause == null ? "navigation-status" : cause.operation();
        FailureDetails failure =
                cause == null ? FailureDetails.message(event.status().detail()) : cause.failure();
        Instant capturedAt = clock.instant();
        String reportId = nextReportId(capturedAt, event.status().requestId());
        NavigationReplayCase replayCase = geometry == null || playerFrame == null || requestedTarget == null
                ? null
                : new NavigationReplayCase(
                        NavigationReplayCase.CURRENT_SCHEMA_VERSION,
                        reportId,
                        NavigationReplayCase.MINECRAFT_GROUND_PROFILE,
                        operation,
                        replayFailureType(failure, operation),
                        geometry,
                        playerFrame,
                        requestedTarget,
                        arrivalTolerance,
                        settings);
        NavigationFailureReport report = new NavigationFailureReport(
                NavigationFailureReport.CURRENT_SCHEMA_VERSION,
                reportId,
                capturedAt,
                event.sequence(),
                operation,
                failure,
                event.status(),
                environment,
                playerFrame,
                queryDiagnostics,
                navigationMesh,
                route,
                executionPlan,
                executionPlanTruncated,
                guidance,
                actuation,
                keyChord,
                blockage,
                replayCase);
        try {
            String destination = sink.persist(report);
            publisher.publish(
                    new NavigationFailureReportPublishedEvent(event.sequence(), reportId, destination, true, "saved"));
        } catch (IOException | RuntimeException persistenceFailure) {
            publisher.publish(new NavigationFailureReportPublishedEvent(
                    event.sequence(), reportId, "", false, safeMessage(persistenceFailure)));
        }
        announcedFailure = null;
    }

    private String nextReportId(Instant capturedAt, long requestId) {
        if (reportCounter == Long.MAX_VALUE) {
            reportCounter = 0L;
        }
        ++reportCounter;
        return "BTS-" + ID_TIME.format(capturedAt) + "-" + requestId + "-" + Long.toString(reportCounter, 36);
    }

    private void resetAttempt() {
        queryDiagnostics = null;
        navigationMesh = null;
        route = List.of();
        executionPlan = List.of();
        executionPlanTruncated = false;
        guidance = null;
        actuation = MovementActuation.idle();
        keyChord = MovementKeyChord.idle();
        blockage = null;
        geometry = null;
        requestedTarget = null;
        arrivalTolerance = 0.0;
        announcedFailure = null;
        lastFailureFingerprint = "";
    }

    private static String safeMessage(Throwable failure) {
        return failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage();
    }

    private static String replayFailureType(FailureDetails failure, String operation) {
        if (failure.type() != null && !failure.type().isBlank()) {
            return failure.type();
        }
        return operation + "-failure";
    }
}
