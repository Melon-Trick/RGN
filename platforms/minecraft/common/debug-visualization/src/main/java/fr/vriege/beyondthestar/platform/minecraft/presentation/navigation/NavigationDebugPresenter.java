package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldCaptureChunk;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureChunksEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationFailureReportPublishedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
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
    private static final int CAPTURE_COLOR = 0x80B388FF;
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
    private static final int NAVMESH_TILE_COLOR = 0x503F51B5;
    private static final int NAVMESH_POLYGON_COLOR = 0x8068D8FF;
    private static final int NAVMESH_EXPLORED_COLOR = 0xB0B388FF;
    private static final int NAVMESH_CORRIDOR_COLOR = 0xFFE8FFFF;
    private static final int NAVMESH_FRONTIER_COLOR = 0xFFFF5D73;
    private static final int NAVMESH_START_COLOR = 0xFF66FF66;
    private static final int NAVMESH_GOAL_COLOR = 0xFFFFD166;
    private static final int OFF_MESH_LINK_COLOR = 0x909C7BFF;
    private static final int CORRIDOR_LINK_COLOR = 0xFFFF9F43;
    private static final int DETACHED_LINK_COLOR = 0xFFFF3D71;
    private static final int ATTACHED_ENDPOINT_COLOR = 0xFFFFC857;
    private static final int HIGH_OFF_MESH_LINK_BUDGET = 1_536;
    private static final int MEDIUM_DETACHED_LINK_BUDGET = 32;
    private static final int HIGH_DETACHED_LINK_BUDGET = 512;
    private static final int MEDIUM_GEOMETRY_TRIANGLE_BUDGET = 1_024;
    private static final int HIGH_GEOMETRY_TRIANGLE_BUDGET = 50_000;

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
    private WorldVector geometryMinimum;
    private WorldVector geometryMaximum;
    private WorldVector planningTarget;
    private NavigationQueryDiagnostics diagnostics;
    private NavigationMeshDebugSnapshot navigationMesh;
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
                .text("Visual " + level.name(), theme.mutedColor())
                .text(targetLabel(), 0xFFB8C7D1);
        if (level.includes(NavigationDebugLevel.MEDIUM)) {
            panel.text(diagnosticLabel(), theme.mutedColor());
            if (capturedTriangleCount > 0 || !captureChunks.isEmpty()) {
                panel.text(renderingLabel(), CAPTURE_GEOMETRY_COLOR);
            }
            if (status.phase() == NavigationPhase.CAPTURING_WORLD) {
                panel.progress(captureProgress, phaseColor(status.phase()));
            }
        }
        if (level == NavigationDebugLevel.HIGH && diagnostics != null) {
            int projectionColor = diagnostics.outcome() == NavigationProjectionOutcome.SUCCESS
                    ? PROJECTION_SUCCESS_COLOR
                    : PROJECTION_FAILURE_COLOR;
            panel.text(projectionLabel(), projectionColor).text(nearbyGeometryLabel(), theme.mutedColor());
            if (diagnostics.outcome() != NavigationProjectionOutcome.SUCCESS) {
                panel.text(likelySourceLabel(), CANDIDATE_SURFACE_COLOR);
            }
        }
        if (level.includes(NavigationDebugLevel.MEDIUM) && navigationMesh != null) {
            panel.text(nativeMeshLabel(), NAVMESH_CORRIDOR_COLOR);
        }
        if (level == NavigationDebugLevel.HIGH && navigationMesh != null) {
            panel.text(
                    "Native mesh: blue tiles · cyan cells · violet explored · white corridor · orange traversals",
                    theme.mutedColor());
        }
        if (level.includes(NavigationDebugLevel.MEDIUM) && guidance != null) {
            panel.text(guidanceLabel(), modeColor(guidance.mode())).text(inputLabel(), theme.mutedColor());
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
        if (level.includes(NavigationDebugLevel.MEDIUM) && geometryMinimum != null && geometryMaximum != null) {
            scene.box(geometryMinimum, geometryMaximum, CAPTURE_COLOR, 1.0F, WorldRenderDepth.DEPTH_TESTED);
        }
        if (level.includes(NavigationDebugLevel.MEDIUM)) {
            appendNativeMesh(scene);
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
        scene.polyline(route, PATH_COLOR, 3.0F, WorldRenderDepth.DEPTH_TESTED);
        if (level.includes(NavigationDebugLevel.MEDIUM)) {
            for (MovementPlanSegment segment : executionSegments) {
                appendExecutionSegment(scene, segment);
            }
            appendMovementGuidance(scene);
            appendQueryDiagnostics(scene, level == NavigationDebugLevel.HIGH);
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
        geometryMinimum = null;
        geometryMaximum = null;
        planningTarget = null;
        captureChunks = List.of();
        mediumGeometryTriangles = List.of();
        highGeometryTriangles = List.of();
        capturedTriangleCount = 0;
        diagnostics = null;
        navigationMesh = null;
        diagnosticTriangles = List.of();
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
        geometryMinimum = geometry.minimum();
        geometryMaximum = geometry.maximum();
        planningTarget = geometry.planningTarget();
        float[] triangles = geometry.triangles();
        capturedTriangleCount = geometry.triangleCount();
        mediumGeometryTriangles = buildGeometryTriangles(triangles, MEDIUM_GEOMETRY_TRIANGLE_BUDGET);
        highGeometryTriangles = capturedTriangleCount <= MEDIUM_GEOMETRY_TRIANGLE_BUDGET
                ? mediumGeometryTriangles
                : buildGeometryTriangles(triangles, HIGH_GEOMETRY_TRIANGLE_BUDGET);
        sceneDirty = true;
    }

    private void onDiagnostics(NavigationQueryDiagnosticsEvent event, EventPublisher publisher) {
        if (event.diagnostics().requestId() == activeRequestId) {
            diagnostics = event.diagnostics();
            diagnosticTriangles = buildDiagnosticTriangles(diagnostics.sampledWalkableTriangles());
            sceneDirty = true;
        }
    }

    private void onNavigationMesh(NavigationMeshDebugEvent event, EventPublisher publisher) {
        if (event.requestId() == activeRequestId) {
            navigationMesh = event.snapshot();
            sceneDirty = true;
        }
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

    private String diagnosticLabel() {
        Runtime runtime = Runtime.getRuntime();
        long usedMebibytes = (runtime.totalMemory() - runtime.freeMemory()) / (1024L * 1024L);
        String detail = status.detail().isBlank() ? "ready" : status.detail();
        return detail + " · heap " + usedMebibytes + " MiB";
    }

    private String guidanceLabel() {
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
            return "Input idle";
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
        return "Input " + (inputs.isEmpty() ? "none" : String.join("+", inputs));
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
                .marker(guidance.routeProjection(), ROUTE_PROJECTION_COLOR, 0.14F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP)
                .line(playerPosition, guidance.routeProjection(), crossTrackColor, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP)
                .arrow(
                        playerPosition,
                        guidance.executionTarget(),
                        EXECUTION_TARGET_COLOR,
                        2.5F,
                        WorldRenderDepth.ALWAYS_ON_TOP);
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

    private void appendCapturedGeometry(WorldScene.Builder scene) {
        boolean detailed = level == NavigationDebugLevel.HIGH;
        List<WorldTriangle> triangles = detailed ? highGeometryTriangles : mediumGeometryTriangles;
        for (WorldTriangle triangle : triangles) {
            scene.primitive(triangle);
        }
    }

    private void appendNativeMesh(WorldScene.Builder scene) {
        if (navigationMesh == null) {
            return;
        }
        boolean detailed = level == NavigationDebugLevel.HIGH;
        navigationMesh
                .tiles()
                .forEach(tile -> scene.box(
                        tile.minimum(), tile.maximum(), NAVMESH_TILE_COLOR, 0.75F, WorldRenderDepth.DEPTH_TESTED));

        for (NavigationMeshPolygon polygon : navigationMesh.polygons()) {
            if (!detailed && !polygon.corridor() && !polygon.start() && !polygon.goal() && !polygon.frontier()) {
                continue;
            }
            List<WorldVector> boundary = liftedClosedBoundary(polygon);
            int color = polygonColor(polygon);
            float width = polygon.corridor() ? 3.25F : polygon.frontier() ? 2.5F : 0.9F;
            WorldRenderDepth depth = polygon.corridor() || polygon.frontier()
                    ? WorldRenderDepth.ALWAYS_ON_TOP
                    : WorldRenderDepth.DEPTH_TESTED;
            scene.polyline(boundary, color, width, depth);

            if (polygon.corridor()) {
                WorldVector center = polygonCenter(polygon).add(new WorldVector(0.0, 0.075, 0.0));
                for (WorldVector vertex : polygon.vertices()) {
                    scene.line(center, lift(vertex, 0.075), NAVMESH_CORRIDOR_COLOR, 1.0F, depth);
                }
            }
            if (polygon.start() || polygon.goal()) {
                scene.marker(
                        polygonCenter(polygon),
                        polygon.start() ? NAVMESH_START_COLOR : NAVMESH_GOAL_COLOR,
                        0.28F,
                        2.5F,
                        WorldRenderDepth.ALWAYS_ON_TOP);
            }
            if (polygon.frontier()) {
                WorldVector center = polygonCenter(polygon);
                scene.marker(center, NAVMESH_FRONTIER_COLOR, 0.18F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP)
                        .line(
                                center,
                                center.add(new WorldVector(0.0, 2.75, 0.0)),
                                NAVMESH_FRONTIER_COLOR,
                                1.75F,
                                WorldRenderDepth.ALWAYS_ON_TOP);
            }
        }

        appendOffMeshLinks(scene, detailed);
        appendProjectionAnchors(scene);
    }

    private void appendOffMeshLinks(WorldScene.Builder scene, boolean detailed) {
        List<NavigationMeshLink> links = navigationMesh.links();
        int regularBudget = detailed ? HIGH_OFF_MESH_LINK_BUDGET : 0;
        int detachedBudget = detailed ? HIGH_DETACHED_LINK_BUDGET : MEDIUM_DETACHED_LINK_BUDGET;
        int regularCount = (int) links.stream()
                .filter(link -> !link.corridor() && (!link.attachmentKnown() || link.fullyAttached()))
                .count();
        int detachedCount = (int) links.stream()
                .filter(link -> link.attachmentKnown() && !link.fullyAttached())
                .count();
        int regularStride = regularBudget == 0
                ? Integer.MAX_VALUE
                : Math.max(1, (regularCount + regularBudget - 1) / regularBudget);
        int detachedStride = Math.max(1, (detachedCount + detachedBudget - 1) / detachedBudget);
        int regularIndex = 0;
        int detachedIndex = 0;
        for (NavigationMeshLink link : links) {
            if (link.attachmentKnown() && !link.fullyAttached()) {
                boolean selected = detachedIndex % detachedStride == 0;
                detachedIndex++;
                if (selected) {
                    appendOffMeshLink(scene, link, false);
                }
                continue;
            }
            if (!link.corridor()) {
                boolean selected = detailed && regularIndex % regularStride == 0;
                regularIndex++;
                if (!selected) {
                    continue;
                }
                appendOffMeshLink(scene, link, false);
                continue;
            }
            appendOffMeshLink(scene, link, true);
        }
    }

    private static void appendOffMeshLink(WorldScene.Builder scene, NavigationMeshLink link, boolean used) {
        int subdivisions = used ? 18 : 10;
        double horizontalDistance =
                Math.sqrt(Math.pow(link.end().x() - link.start().x(), 2.0)
                        + Math.pow(link.end().z() - link.start().z(), 2.0));
        double arcHeight = Math.max(0.45, Math.min(2.2, horizontalDistance * 0.22));
        List<WorldVector> arc = new ArrayList<>(subdivisions + 1);
        for (int index = 0; index <= subdivisions; index++) {
            double alpha = (double) index / subdivisions;
            double inverse = 1.0 - alpha;
            arc.add(new WorldVector(
                    link.start().x() * inverse + link.end().x() * alpha,
                    link.start().y() * inverse + link.end().y() * alpha + 4.0 * alpha * inverse * arcHeight,
                    link.start().z() * inverse + link.end().z() * alpha));
        }
        boolean detached = link.attachmentKnown() && !link.fullyAttached();
        int color = detached ? DETACHED_LINK_COLOR : used ? CORRIDOR_LINK_COLOR : OFF_MESH_LINK_COLOR;
        float width = detached ? 2.25F : used ? 4.0F : 1.0F;
        WorldRenderDepth depth = used || detached ? WorldRenderDepth.ALWAYS_ON_TOP : WorldRenderDepth.DEPTH_TESTED;
        scene.polyline(arc, color, width, depth);
        if (detached) {
            scene.marker(
                            link.start(),
                            link.startAttached() ? ATTACHED_ENDPOINT_COLOR : DETACHED_LINK_COLOR,
                            link.startAttached() ? 0.14F : 0.24F,
                            2.25F,
                            depth)
                    .marker(
                            link.end(),
                            link.endAttached() ? ATTACHED_ENDPOINT_COLOR : DETACHED_LINK_COLOR,
                            link.endAttached() ? 0.14F : 0.24F,
                            2.25F,
                            depth);
        }
        if (used) {
            scene.marker(link.start(), CORRIDOR_LINK_COLOR, 0.2F, 2.0F, depth)
                    .arrow(arc.get(arc.size() - 2), link.end(), CORRIDOR_LINK_COLOR, 3.0F, depth)
                    .marker(link.end(), NAVMESH_GOAL_COLOR, 0.2F, 2.0F, depth);
        }
    }

    private void appendProjectionAnchors(WorldScene.Builder scene) {
        navigationMesh.projectedStart().ifPresent(projected -> {
            scene.marker(projected, NAVMESH_START_COLOR, 0.22F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
            if (!projected.equals(navigationMesh.queryStart())) {
                scene.arrow(
                        navigationMesh.queryStart(),
                        projected,
                        NAVMESH_START_COLOR,
                        1.5F,
                        WorldRenderDepth.ALWAYS_ON_TOP);
            }
        });
        navigationMesh.projectedGoal().ifPresent(projected -> {
            scene.marker(projected, NAVMESH_GOAL_COLOR, 0.22F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
            if (!projected.equals(navigationMesh.queryGoal())) {
                scene.arrow(
                        navigationMesh.queryGoal(),
                        projected,
                        NAVMESH_GOAL_COLOR,
                        1.5F,
                        WorldRenderDepth.ALWAYS_ON_TOP);
            }
        });
    }

    private static List<WorldVector> liftedClosedBoundary(NavigationMeshPolygon polygon) {
        List<WorldVector> result = new ArrayList<>(polygon.vertices().size() + 1);
        double height = polygon.corridor() ? 0.075 : 0.035;
        polygon.vertices().forEach(vertex -> result.add(lift(vertex, height)));
        result.add(result.getFirst());
        return result;
    }

    private static WorldVector lift(WorldVector vector, double height) {
        return new WorldVector(vector.x(), vector.y() + height, vector.z());
    }

    private static WorldVector polygonCenter(NavigationMeshPolygon polygon) {
        WorldVector sum = WorldVector.ZERO;
        for (WorldVector vertex : polygon.vertices()) {
            sum = sum.add(vertex);
        }
        return sum.multiply(1.0 / polygon.vertices().size());
    }

    private static int polygonColor(NavigationMeshPolygon polygon) {
        if (polygon.start()) {
            return NAVMESH_START_COLOR;
        }
        if (polygon.goal()) {
            return NAVMESH_GOAL_COLOR;
        }
        if (polygon.frontier()) {
            return NAVMESH_FRONTIER_COLOR;
        }
        if (polygon.corridor()) {
            return NAVMESH_CORRIDOR_COLOR;
        }
        return polygon.explored() ? NAVMESH_EXPLORED_COLOR : NAVMESH_POLYGON_COLOR;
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

    private static List<WorldTriangle> buildDiagnosticTriangles(float[] triangles) {
        List<WorldTriangle> result = new ArrayList<>(triangles.length / 9);
        for (int index = 0; index < triangles.length; index += 9) {
            result.add(new WorldTriangle(
                    vector(triangles, index),
                    vector(triangles, index + 3),
                    vector(triangles, index + 6),
                    CANDIDATE_SURFACE_COLOR,
                    1.0F,
                    WorldRenderDepth.ALWAYS_ON_TOP));
        }
        return List.copyOf(result);
    }

    private static List<WorldTriangle> buildGeometryTriangles(float[] triangles, int maximumTriangles) {
        int triangleCount = triangles.length / 9;
        int faceCount = (triangleCount + 1) / 2;
        int selectedFaceCount = Math.min(faceCount, Math.max(1, maximumTriangles / 2));
        List<WorldTriangle> result = new ArrayList<>(Math.min(triangleCount, selectedFaceCount * 2));
        for (int selectedFace = 0; selectedFace < selectedFaceCount; ++selectedFace) {
            int faceIndex = faceCount <= selectedFaceCount
                    ? selectedFace
                    : (int) ((long) selectedFace * faceCount / selectedFaceCount);
            int firstTriangle = faceIndex * 2;
            result.add(geometryTriangle(triangles, firstTriangle));
            if (firstTriangle + 1 < triangleCount && result.size() < maximumTriangles) {
                result.add(geometryTriangle(triangles, firstTriangle + 1));
            }
        }
        return List.copyOf(result);
    }

    private static WorldTriangle geometryTriangle(float[] triangles, int triangleIndex) {
        int offset = triangleIndex * 9;
        return new WorldTriangle(
                vector(triangles, offset),
                vector(triangles, offset + 3),
                vector(triangles, offset + 6),
                CAPTURE_GEOMETRY_COLOR,
                0.65F,
                WorldRenderDepth.DEPTH_TESTED);
    }

    private static WorldVector vector(float[] values, int offset) {
        return new WorldVector(values[offset], values[offset + 1], values[offset + 2]);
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
        geometryMinimum = null;
        geometryMaximum = null;
        planningTarget = null;
        diagnostics = null;
        navigationMesh = null;
        guidance = null;
        actuation = MovementActuation.idle();
        keyChord = MovementKeyChord.idle();
        failureReport = null;
        captureProgress = 0.0;
        sceneDirty = true;
    }
}
