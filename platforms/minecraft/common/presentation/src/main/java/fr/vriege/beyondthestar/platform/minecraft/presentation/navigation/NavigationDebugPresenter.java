package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldCaptureChunk;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationCorridorMesh;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCaptureChunksEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCorridorEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureReportPublishedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudPanel;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudTheme;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldTriangle;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * Converts navigation events into immutable 2D and 3D presentation models.
 *
 * <p>The presenter owns every navigation-specific visual decision. Host adapters only measure
 * text, draw primitives and connect their rendering lifecycle.</p>
 */
public final class NavigationDebugPresenter implements PlatformModule {
    private static final int PRIORITY = -1_000;
    private static final int PANEL_WIDTH = 360;
    private static final int PATH_COLOR = 0xFF29B6F6;
    private static final int GOAL_COLOR = 0xFF66FF66;
    private static final int PLAYER_COLOR = 0xFFFFFFFF;
    private static final int CAPTURE_GEOMETRY_COLOR = 0x804DD0E1;
    private static final int SEGMENT_GOAL_COLOR = 0xFFFFC857;
    private static final int PROJECTION_FAILURE_COLOR = 0xFFFF5D73;
    private static final int PROJECTION_SUCCESS_COLOR = 0xFF66FF66;
    private static final int CANDIDATE_SURFACE_COLOR = 0xFFFFC857;
    private static final int NATIVE_TARGET_COLOR = 0xFFB388FF;
    private static final int EXECUTION_TARGET_COLOR = 0xFFFFC857;
    private static final int ROUTE_PROJECTION_COLOR = 0xFF66FF66;
    private static final int CROSS_TRACK_FAILURE_COLOR = 0xFFFF5D73;
    private static final int FAILURE_REPORT_COLOR = 0xFFFFC857;
    private static final int MEDIUM_GEOMETRY_TRIANGLE_BUDGET = 1_024;
    private static final int HIGH_GEOMETRY_TRIANGLE_BUDGET = 12_000;
    private static final double HIGH_GEOMETRY_ROUTE_RADIUS_SQUARED = 100.0;

    private final HudTheme theme = HudTheme.navigation();

    private NavigationStatus status = NavigationStatus.idle();
    private long activeRequestId;
    private List<WorldVector> route = List.of();
    private List<MovementPlanSegment> executionSegments = List.of();
    private List<WorldCaptureChunk> captureChunks = List.of();
    private List<WorldTriangle> mediumGeometryTriangles = List.of();
    private List<WorldTriangle> highGeometryTriangles = List.of();
    private List<WorldTriangle> diagnosticTriangles = List.of();
    private int capturedTriangleCount;
    private WorldVector previousPlayerPosition;
    private WorldVector playerPosition;
    private WorldVector planningTarget;
    private NavigationQueryDiagnostics diagnostics;
    private NavigationMeshDebugSnapshot navigationMesh;
    private List<NavigationCorridorMesh> selectedCorridors = List.of();
    private boolean hasSelectedCorridors;
    private WorldScene corridorBoundaries;
    private WorldScene corridorDetails;
    private MovementGuidance guidance;
    private MovementActuation actuation = MovementActuation.idle();
    private MovementKeyChord keyChord = MovementKeyChord.idle();
    private NavigationFailureReportPublishedEvent failureReport;
    private double captureProgress;
    private NavigationDebugLevel level = NavigationDebugLevel.MEDIUM;
    private NavigationDebugLevel lastVisibleLevel = NavigationDebugLevel.MEDIUM;
    private boolean sceneDirty = true;
    private WorldScene cachedScene;

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationCaptureProgressEvent.class, PRIORITY, this::onProgress);
        router.subscribe(NavigationCaptureChunksEvent.class, PRIORITY, this::onCaptureChunks);
        router.subscribe(NavigationGeometryEvent.class, PRIORITY, this::onGeometry);
        router.subscribe(NavigationMeshDebugEvent.class, PRIORITY, this::onNavigationMesh);
        router.subscribe(NavigationCorridorEvent.class, PRIORITY, this::onCorridors);
        router.subscribe(NavigationQueryDiagnosticsEvent.class, PRIORITY, this::onDiagnostics);
        router.subscribe(NavigationExecutionPlanEvent.class, PRIORITY, this::onExecutionPlan);
        router.subscribe(NavigationFailureReportPublishedEvent.class, PRIORITY, this::onFailureReport);
        router.subscribe(NavigationStatusEvent.class, PRIORITY, this::onStatus);
        router.subscribe(NavigationRouteEvent.class, PRIORITY, this::onRoute);
        router.subscribe(MovementGuidanceEvent.class, PRIORITY, this::onGuidance);
        router.subscribe(MovementActuationEvent.class, PRIORITY, this::onActuation);
        router.subscribe(MovementKeyChordEvent.class, PRIORITY, this::onKeyChord);
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> clear());
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    public boolean toggle() {
        setLevel(enabled() ? NavigationDebugLevel.NONE : lastVisibleLevel);
        return enabled();
    }

    public boolean setEnabled(boolean value) {
        setLevel(value ? lastVisibleLevel : NavigationDebugLevel.NONE);
        return enabled();
    }

    public boolean enabled() {
        return level != NavigationDebugLevel.NONE;
    }

    public NavigationDebugLevel level() {
        return level;
    }

    public NavigationDebugLevel setLevel(NavigationDebugLevel value) {
        NavigationDebugLevel requested = java.util.Objects.requireNonNull(value, "value");
        if (requested != NavigationDebugLevel.NONE) {
            lastVisibleLevel = requested;
        }
        if (level != requested) {
            level = requested;
            if (level != NavigationDebugLevel.HIGH) {
                corridorDetails = null;
            }
            sceneDirty = true;
        }
        return level;
    }

    public int preferredPanelWidth() {
        return PANEL_WIDTH;
    }

    public HudTheme theme() {
        return theme;
    }

    /** Returns the current immutable HUD model. */
    public HudPanel panel() {
        HudPanel.Builder panel = HudPanel.builder("BeyondTheStars Navigation", phaseColor(status.phase()))
                .text(phaseLabel(), phaseColor(status.phase()))
                .text(targetLabel(), 0xFFB8C7D1)
                .text(statusLabel(), theme.mutedColor());
        if (status.phase() == NavigationPhase.CAPTURING_WORLD) {
            panel.progress(captureProgress, phaseColor(status.phase()));
        }
        if (diagnostics != null && diagnostics.outcome() != NavigationProjectionOutcome.SUCCESS) {
            int projectionColor = diagnostics.outcome() == NavigationProjectionOutcome.SUCCESS
                    ? PROJECTION_SUCCESS_COLOR
                    : PROJECTION_FAILURE_COLOR;
            panel.text(projectionLabel(), projectionColor);
        }
        if (navigationMesh != null
                && (navigationMesh.queryState() != NavigationMeshQueryState.SUCCESS
                        || navigationMesh.generatedLinkLimitReached())) {
            panel.text(meshIssueLabel(), PROJECTION_FAILURE_COLOR);
        }
        if (status.phase() == NavigationPhase.FOLLOWING_PATH) {
            panel.text(inputLabel(), theme.mutedColor());
        }
        if (failureReport != null) {
            panel.text(failureReportLabel(), FAILURE_REPORT_COLOR);
        }
        return panel.build();
    }

    /** Returns the current immutable world-space scene. */
    public WorldScene scene() {
        if (!sceneDirty && cachedScene != null) {
            return cachedScene;
        }
        WorldScene.Builder scene = WorldScene.builder();
        if (!enabled()) {
            return cache(scene.build());
        }
        if (level.includes(NavigationDebugLevel.MEDIUM)) {
            NavigationMeshSceneComposer.append(
                    scene, navigationMesh, level == NavigationDebugLevel.HIGH, route, hasSelectedCorridors);
            if (corridorBoundaries == null) {
                corridorBoundaries = NavigationCorridorSceneComposer.boundaries(selectedCorridors);
            }
            corridorBoundaries.primitives().forEach(scene::primitive);
            if (level == NavigationDebugLevel.HIGH) {
                if (corridorDetails == null) {
                    corridorDetails = NavigationCorridorSceneComposer.detail(selectedCorridors);
                }
                corridorDetails.primitives().forEach(scene::primitive);
            }
        }
        if (level == NavigationDebugLevel.HIGH) {
            appendCapturedGeometry(scene);
        }
        if (playerPosition != null) {
            scene.movingMarker(
                    previousPlayerPosition == null ? playerPosition : previousPlayerPosition,
                    playerPosition,
                    PLAYER_COLOR,
                    0.2F,
                    2.0F,
                    WorldRenderDepth.DEPTH_TESTED);
        }
        if (level.includes(NavigationDebugLevel.MEDIUM)
                && planningTarget != null
                && !planningTarget.equals(status.target())) {
            scene.marker(planningTarget, SEGMENT_GOAL_COLOR, 0.45F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        if (status.target() != null) {
            scene.marker(status.target(), GOAL_COLOR, 0.55F, 2.5F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        if (!level.includes(NavigationDebugLevel.MEDIUM) || executionSegments.isEmpty()) {
            scene.polyline(route, PATH_COLOR, 3.0F, WorldRenderDepth.DEPTH_TESTED);
        }
        if (level.includes(NavigationDebugLevel.MEDIUM)) {
            for (MovementPlanSegment segment : executionSegments) {
                appendExecutionSegment(scene, segment);
            }
            appendMovementGuidance(scene);
            appendQueryDiagnostics(scene, level == NavigationDebugLevel.HIGH);
            if (level == NavigationDebugLevel.HIGH) {
                scene.polyline(route, PATH_COLOR, 1.0F, WorldRenderDepth.DEPTH_TESTED);
            }
        }
        return cache(scene.build());
    }

    private static void appendExecutionSegment(WorldScene.Builder scene, MovementPlanSegment segment) {
        if (segment.mode() != MovementMode.JUMP) {
            scene.line(segment.from(), segment.to(), modeColor(segment.mode()), 4.0F, WorldRenderDepth.DEPTH_TESTED);
            return;
        }
        final int subdivisions = 12;
        double verticalDifference = Math.abs(segment.to().y() - segment.from().y());
        double arcHeight = Math.max(0.6, 0.45 + verticalDifference * 0.25);
        List<WorldVector> arc = new ArrayList<>(subdivisions + 1);
        for (int index = 0; index <= subdivisions; ++index) {
            double alpha = (double) index / subdivisions;
            double inverse = 1.0 - alpha;
            arc.add(new WorldVector(
                    segment.from().x() * inverse + segment.to().x() * alpha,
                    segment.from().y() * inverse + segment.to().y() * alpha + 4.0 * alpha * inverse * arcHeight,
                    segment.from().z() * inverse + segment.to().z() * alpha));
        }
        scene.polyline(arc, modeColor(segment.mode()), 4.0F, WorldRenderDepth.DEPTH_TESTED);
    }

    private WorldScene cache(WorldScene scene) {
        cachedScene = scene;
        sceneDirty = false;
        return scene;
    }

    private void onTarget(NavigationTargetEvent event, EventPublisher publisher) {
        activeRequestId = event.sequence();
        route = List.of();
        executionSegments = List.of();
        planningTarget = null;
        captureChunks = List.of();
        mediumGeometryTriangles = List.of();
        highGeometryTriangles = List.of();
        capturedTriangleCount = 0;
        diagnostics = null;
        navigationMesh = null;
        diagnosticTriangles = List.of();
        clearCorridors();
        guidance = null;
        actuation = MovementActuation.idle();
        keyChord = MovementKeyChord.idle();
        failureReport = null;
        captureProgress = 0.0;
        sceneDirty = true;
    }

    private void onProgress(NavigationCaptureProgressEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            captureProgress = event.progress();
        }
    }

    private void onCaptureChunks(NavigationCaptureChunksEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            captureChunks = event.chunks();
            sceneDirty = true;
        }
    }

    private void onRoute(NavigationRouteEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            route = event.points();
            sceneDirty = true;
        }
    }

    private void onExecutionPlan(NavigationExecutionPlanEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            executionSegments = event.segments();
            sceneDirty = true;
        }
    }

    private void onGuidance(MovementGuidanceEvent event, EventPublisher publisher) {
        guidance = event.guidance();
        sceneDirty = true;
    }

    private void onActuation(MovementActuationEvent event, EventPublisher publisher) {
        actuation = event.actuation();
    }

    private void onKeyChord(MovementKeyChordEvent event, EventPublisher publisher) {
        keyChord = event.chord();
    }

    private void onFailureReport(NavigationFailureReportPublishedEvent event, EventPublisher publisher) {
        failureReport = event;
    }

    private void onGeometry(NavigationGeometryEvent event, EventPublisher publisher) {
        if (event.requestId() != activeRequestId) {
            return;
        }
        WorldGeometry geometry = event.geometry();
        planningTarget = geometry.planningTarget();
        float[] triangles = geometry.triangles();
        capturedTriangleCount = geometry.triangleCount();
        mediumGeometryTriangles =
                NavigationGeometrySampler.captured(triangles, MEDIUM_GEOMETRY_TRIANGLE_BUDGET, CAPTURE_GEOMETRY_COLOR);
        highGeometryTriangles = capturedTriangleCount <= MEDIUM_GEOMETRY_TRIANGLE_BUDGET
                ? mediumGeometryTriangles
                : NavigationGeometrySampler.captured(triangles, HIGH_GEOMETRY_TRIANGLE_BUDGET, CAPTURE_GEOMETRY_COLOR);
        sceneDirty = true;
    }

    private void onDiagnostics(NavigationQueryDiagnosticsEvent event, EventPublisher publisher) {
        if (event.diagnostics().requestId() == activeRequestId) {
            diagnostics = event.diagnostics();
            diagnosticTriangles = NavigationGeometrySampler.diagnostic(
                    diagnostics.sampledWalkableTriangles(), CANDIDATE_SURFACE_COLOR);
            sceneDirty = true;
        }
    }

    private void onNavigationMesh(NavigationMeshDebugEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            navigationMesh = event.snapshot();
            sceneDirty = true;
        }
    }

    private void onCorridors(NavigationCorridorEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            selectedCorridors = event.corridors();
            hasSelectedCorridors = true;
            corridorBoundaries = null;
            corridorDetails = null;
            sceneDirty = true;
        }
    }

    private void clearCorridors() {
        selectedCorridors = List.of();
        hasSelectedCorridors = false;
        corridorBoundaries = null;
        corridorDetails = null;
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        previousPlayerPosition = playerPosition;
        playerPosition = event.frame().position();
        sceneDirty = true;
    }

    private void onStatus(NavigationStatusEvent event, EventPublisher publisher) {
        status = event.status();
        if (status.requestId() != 0L) {
            activeRequestId = status.requestId();
        }
        if (status.phase() != NavigationPhase.FOLLOWING_PATH) {
            guidance = null;
            actuation = MovementActuation.idle();
        }
        sceneDirty = true;
    }

    private String phaseLabel() {
        String phase = status.phase().name().replace('_', ' ');
        return status.requestId() == 0L ? phase : phase + "  #" + status.requestId();
    }

    private String targetLabel() {
        WorldVector target = status.target();
        if (target == null) {
            return "No active goal";
        }
        return String.format(
                Locale.ROOT,
                "Goal %.1f  %.1f  %.1f · %d route points",
                target.x(),
                target.y(),
                target.z(),
                route.size());
    }

    private String statusLabel() {
        return switch (status.phase()) {
            case IDLE -> "Ready";
            case CAPTURING_WORLD -> "Scanning the world";
            case BUILDING_NAVIGATION, FINDING_PATH -> "Computing the route";
            case FOLLOWING_PATH -> "Following the route";
            case COMPLETED -> status.detail().contains("preview") ? "Preview ready" : "Complete";
            case CANCELLED -> "Stopped";
            case FAILED -> "Navigation failed · /bts report";
        };
    }

    private String guidanceLabel() {
        if (!guidance.projectionKnown()) {
            return guidance.mode() + " · segment " + guidance.segmentIndex() + " · native point "
                    + guidance.pathPointIndex();
        }
        return String.format(
                Locale.ROOT,
                "%s · segment %d · native point %d · cross-track %.2f",
                guidance.mode(),
                guidance.segmentIndex(),
                guidance.pathPointIndex(),
                guidance.crossTrackError());
    }

    private String inputLabel() {
        if (!actuation.active()) {
            return "Keys —";
        }
        List<String> inputs = new ArrayList<>(5);
        if (keyChord.forward() > 0) {
            inputs.add("Z");
        } else if (keyChord.forward() < 0) {
            inputs.add("S");
        }
        if (keyChord.strafe() < 0) {
            inputs.add("Q");
        } else if (keyChord.strafe() > 0) {
            inputs.add("D");
        }
        if (actuation.jump()) {
            inputs.add("JUMP");
        }
        if (actuation.sprint()) {
            inputs.add("SPRINT");
        }
        if (actuation.crouch()) {
            inputs.add("CROUCH");
        }
        return "Keys " + (inputs.isEmpty() ? "—" : String.join(" + ", inputs));
    }

    private String failureReportLabel() {
        return failureReport.persisted()
                ? "Report " + failureReport.reportId() + " · /bts report"
                : "Report " + failureReport.reportId() + " · write failed: " + failureReport.detail();
    }

    private void appendMovementGuidance(WorldScene.Builder scene) {
        if (guidance == null || playerPosition == null) {
            return;
        }
        int crossTrackColor = guidance.corridorExceeded() ? CROSS_TRACK_FAILURE_COLOR : ROUTE_PROJECTION_COLOR;
        scene.marker(guidance.nativeTarget(), NATIVE_TARGET_COLOR, 0.16F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP)
                .marker(guidance.executionTarget(), EXECUTION_TARGET_COLOR, 0.22F, 2.5F, WorldRenderDepth.ALWAYS_ON_TOP)
                .arrow(
                        playerPosition,
                        guidance.executionTarget(),
                        EXECUTION_TARGET_COLOR,
                        2.5F,
                        WorldRenderDepth.ALWAYS_ON_TOP);
        if (guidance.projectionKnown()) {
            scene.marker(
                            guidance.routeProjection(),
                            ROUTE_PROJECTION_COLOR,
                            0.14F,
                            2.0F,
                            WorldRenderDepth.ALWAYS_ON_TOP)
                    .line(
                            playerPosition,
                            guidance.routeProjection(),
                            crossTrackColor,
                            2.0F,
                            WorldRenderDepth.ALWAYS_ON_TOP);
        }
    }

    private String projectionLabel() {
        return String.format(
                Locale.ROOT,
                "Projection %s · range ±%.1f horizontal / ±%.1f vertical",
                diagnostics.outcome().name().replace('_', ' '),
                diagnostics.horizontalProjectionExtent(),
                diagnostics.verticalProjectionExtent());
    }

    private String nearbyGeometryLabel() {
        return String.format(
                Locale.ROOT,
                "Nearby %d walkable candidates / %d input tris · %d navmesh polys",
                diagnostics.nearbyWalkableTriangleCount(),
                diagnostics.nearbyTriangleCount(),
                diagnostics.polygonCount());
    }

    private String renderingLabel() {
        int displayedTriangles =
                level == NavigationDebugLevel.HIGH ? highGeometryTriangles.size() : mediumGeometryTriangles.size();
        long routeChunks =
                captureChunks.stream().filter(WorldCaptureChunk::routeChunk).count();
        return String.format(
                Locale.ROOT,
                "Input %d/%d surface tris · %d source regions (%d route)",
                displayedTriangles,
                capturedTriangleCount,
                captureChunks.size(),
                routeChunks);
    }

    private String nativeMeshLabel() {
        long explored = navigationMesh.polygons().stream()
                .filter(NavigationMeshPolygon::explored)
                .count();
        long corridor = navigationMesh.polygons().stream()
                .filter(NavigationMeshPolygon::corridor)
                .count();
        long usedLinks = navigationMesh.links().stream()
                .filter(NavigationMeshLink::corridor)
                .count();
        long readyLinks = navigationMesh.fullyAttachedLinkCount();
        long detachedLinks = navigationMesh.detachedLinkCount();
        long unknownLinks = navigationMesh.unknownAttachmentLinkCount();
        return String.format(
                Locale.ROOT,
                "Native %s · %d tiles · %d polys (%d explored / %d corridor) · %d links (%d ready / %d detached / %d unknown / %d used)%s",
                navigationMesh.queryState().name().replace('_', ' '),
                navigationMesh.tiles().size(),
                navigationMesh.polygons().size(),
                explored,
                corridor,
                navigationMesh.links().size(),
                readyLinks,
                detachedLinks,
                unknownLinks,
                usedLinks,
                navigationMesh.generatedLinkLimitReached() ? " · LINK LIMIT REACHED" : "");
    }

    private String meshIssueLabel() {
        if (navigationMesh.generatedLinkLimitReached()) {
            return "Navigation link limit reached · /bts report";
        }
        return "Navigation mesh: " + navigationMesh.queryState().name().replace('_', ' ');
    }

    private void appendCapturedGeometry(WorldScene.Builder scene) {
        List<WorldVector> focus = NavigationRenderFocus.path(route, navigationMesh);
        for (WorldTriangle triangle : highGeometryTriangles) {
            if (focus.size() >= 2
                    && NavigationRenderFocus.distanceSquared(center(triangle), focus)
                            > HIGH_GEOMETRY_ROUTE_RADIUS_SQUARED) {
                continue;
            }
            scene.primitive(triangle);
        }
    }

    private static WorldVector center(WorldTriangle triangle) {
        return triangle.a().add(triangle.b()).add(triangle.c()).multiply(1.0 / 3.0);
    }

    private String likelySourceLabel() {
        if (diagnostics.nearbyWalkableTriangleCount() == 0) {
            return "Likely source: Minecraft capture or airborne/non-walkable start";
        }
        return "Likely source: navmesh bake clearance, erosion or local rasterization";
    }

    private void appendQueryDiagnostics(WorldScene.Builder scene, boolean detailed) {
        if (diagnostics == null) {
            return;
        }
        boolean rejected = diagnostics.outcome() != NavigationProjectionOutcome.SUCCESS;
        int queryColor = rejected ? PROJECTION_FAILURE_COLOR : PROJECTION_SUCCESS_COLOR;
        scene.marker(diagnostics.start(), queryColor, 0.3F, 2.5F, WorldRenderDepth.ALWAYS_ON_TOP)
                .marker(diagnostics.goal(), GOAL_COLOR, 0.3F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
        if (!detailed) {
            return;
        }
        double horizontal = diagnostics.horizontalProjectionExtent();
        double vertical = diagnostics.verticalProjectionExtent();
        WorldVector start = diagnostics.start();
        scene.box(
                new WorldVector(start.x() - horizontal, start.y() - vertical, start.z() - horizontal),
                new WorldVector(start.x() + horizontal, start.y() + vertical, start.z() + horizontal),
                queryColor,
                1.5F,
                WorldRenderDepth.ALWAYS_ON_TOP);
        if (rejected && playerPosition != null && !playerPosition.equals(start)) {
            scene.arrow(start, playerPosition, SEGMENT_GOAL_COLOR, 1.5F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        for (WorldTriangle triangle : diagnosticTriangles) {
            scene.primitive(triangle);
        }
    }

    private static int phaseColor(NavigationPhase phase) {
        return switch (phase) {
            case IDLE, CANCELLED -> 0xFF8295A1;
            case CAPTURING_WORLD -> 0xFFFFC857;
            case BUILDING_NAVIGATION, FINDING_PATH -> 0xFFB388FF;
            case FOLLOWING_PATH -> 0xFF29B6F6;
            case COMPLETED -> 0xFF66FF66;
            case FAILED -> 0xFFFF5D73;
        };
    }

    private static int modeColor(MovementMode mode) {
        return switch (mode) {
            case WALK -> 0xFF29B6F6;
            case STEP_UP -> 0xFF66FF66;
            case STEP_DOWN -> 0xFF4DD0E1;
            case JUMP -> 0xFFFFC857;
            case FALL -> 0xFFFF8A65;
        };
    }

    private void clear() {
        status = NavigationStatus.idle();
        activeRequestId = 0L;
        route = List.of();
        executionSegments = List.of();
        captureChunks = List.of();
        mediumGeometryTriangles = List.of();
        highGeometryTriangles = List.of();
        diagnosticTriangles = List.of();
        capturedTriangleCount = 0;
        previousPlayerPosition = null;
        playerPosition = null;
        planningTarget = null;
        diagnostics = null;
        navigationMesh = null;
        guidance = null;
        clearCorridors();
        actuation = MovementActuation.idle();
        keyChord = MovementKeyChord.idle();
        failureReport = null;
        captureProgress = 0.0;
        sceneDirty = true;
    }
}
