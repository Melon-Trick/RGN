package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationGeometryEvent;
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
    private static final int SEGMENT_GOAL_COLOR = 0xFFFFC857;
    private static final int PROJECTION_FAILURE_COLOR = 0xFFFF5D73;
    private static final int PROJECTION_SUCCESS_COLOR = 0xFF66FF66;
    private static final int CANDIDATE_SURFACE_COLOR = 0xFFFFC857;
    private static final int NATIVE_TARGET_COLOR = 0xFFB388FF;
    private static final int EXECUTION_TARGET_COLOR = 0xFFFFC857;
    private static final int ROUTE_PROJECTION_COLOR = 0xFF66FF66;
    private static final int CROSS_TRACK_FAILURE_COLOR = 0xFFFF5D73;

    private final HudTheme theme = HudTheme.navigation();

    private NavigationStatus status = NavigationStatus.idle();
    private List<WorldVector> route = List.of();
    private List<MovementPlanSegment> executionSegments = List.of();
    private List<WorldTriangle> diagnosticTriangles = List.of();
    private WorldVector previousPlayerPosition;
    private WorldVector playerPosition;
    private WorldVector geometryMinimum;
    private WorldVector geometryMaximum;
    private WorldVector planningTarget;
    private NavigationQueryDiagnostics diagnostics;
    private MovementGuidance guidance;
    private MovementActuation actuation = MovementActuation.idle();
    private double captureProgress;
    private boolean enabled = true;
    private boolean sceneDirty = true;
    private WorldScene cachedScene;

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationCaptureProgressEvent.class, PRIORITY, this::onProgress);
        router.subscribe(NavigationGeometryEvent.class, PRIORITY, this::onGeometry);
        router.subscribe(NavigationQueryDiagnosticsEvent.class, PRIORITY, this::onDiagnostics);
        router.subscribe(NavigationExecutionPlanEvent.class, PRIORITY, this::onExecutionPlan);
        router.subscribe(NavigationStatusEvent.class, PRIORITY, this::onStatus);
        router.subscribe(NavigationRouteEvent.class, PRIORITY, this::onRoute);
        router.subscribe(MovementGuidanceEvent.class, PRIORITY, this::onGuidance);
        router.subscribe(MovementActuationEvent.class, PRIORITY, this::onActuation);
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> clear());
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
    }

    public boolean toggle() {
        enabled = !enabled;
        sceneDirty = true;
        return enabled;
    }

    public boolean setEnabled(boolean value) {
        if (enabled != value) {
            enabled = value;
            sceneDirty = true;
        }
        return enabled;
    }

    public boolean enabled() {
        return enabled;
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
                .text(diagnosticLabel(), theme.mutedColor());
        if (status.phase() == NavigationPhase.CAPTURING_WORLD) {
            panel.progress(captureProgress, phaseColor(status.phase()));
        }
        if (diagnostics != null && diagnostics.outcome() != NavigationProjectionOutcome.SUCCESS) {
            panel.text(projectionLabel(), PROJECTION_FAILURE_COLOR)
                    .text(nearbyGeometryLabel(), theme.mutedColor())
                    .text(likelySourceLabel(), CANDIDATE_SURFACE_COLOR);
        }
        if (guidance != null) {
            panel.text(guidanceLabel(), modeColor(guidance.mode())).text(inputLabel(), theme.mutedColor());
        }
        return panel.build();
    }

    /** Returns the current immutable world-space scene. */
    public WorldScene scene() {
        if (!sceneDirty && cachedScene != null) {
            return cachedScene;
        }
        WorldScene.Builder scene = WorldScene.builder();
        if (!enabled) {
            return cache(scene.build());
        }
        if (geometryMinimum != null && geometryMaximum != null) {
            scene.box(geometryMinimum, geometryMaximum, CAPTURE_COLOR, 1.0F, WorldRenderDepth.DEPTH_TESTED);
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
        if (planningTarget != null && !planningTarget.equals(status.target())) {
            scene.marker(planningTarget, SEGMENT_GOAL_COLOR, 0.45F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        if (status.target() != null) {
            scene.marker(status.target(), GOAL_COLOR, 0.55F, 2.5F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        scene.polyline(route, PATH_COLOR, 3.0F, WorldRenderDepth.DEPTH_TESTED);
        for (MovementPlanSegment segment : executionSegments) {
            appendExecutionSegment(scene, segment);
        }
        appendMovementGuidance(scene);
        appendQueryDiagnostics(scene);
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
        route = List.of();
        executionSegments = List.of();
        geometryMinimum = null;
        geometryMaximum = null;
        planningTarget = null;
        diagnostics = null;
        diagnosticTriangles = List.of();
        guidance = null;
        actuation = MovementActuation.idle();
        captureProgress = 0.0;
        sceneDirty = true;
    }

    private void onProgress(NavigationCaptureProgressEvent event, EventPublisher publisher) {
        if (event.requestId() == status.requestId()) {
            captureProgress = event.progress();
        }
    }

    private void onRoute(NavigationRouteEvent event, EventPublisher publisher) {
        if (event.requestId() == status.requestId()) {
            route = event.points();
            sceneDirty = true;
        }
    }

    private void onExecutionPlan(NavigationExecutionPlanEvent event, EventPublisher publisher) {
        if (event.requestId() == status.requestId()) {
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

    private void onGeometry(NavigationGeometryEvent event, EventPublisher publisher) {
        if (event.requestId() != status.requestId()) {
            return;
        }
        WorldGeometry geometry = event.geometry();
        geometryMinimum = geometry.minimum();
        geometryMaximum = geometry.maximum();
        planningTarget = geometry.planningTarget();
        sceneDirty = true;
    }

    private void onDiagnostics(NavigationQueryDiagnosticsEvent event, EventPublisher publisher) {
        if (event.diagnostics().requestId() == status.requestId()) {
            diagnostics = event.diagnostics();
            diagnosticTriangles = buildDiagnosticTriangles(diagnostics.sampledWalkableTriangles());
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
        if (actuation.forward() > 0.0F) {
            inputs.add("W");
        } else if (actuation.forward() < 0.0F) {
            inputs.add("S");
        }
        if (actuation.strafe() < 0.0F) {
            inputs.add("A");
        } else if (actuation.strafe() > 0.0F) {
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

    private String likelySourceLabel() {
        if (diagnostics.nearbyWalkableTriangleCount() == 0) {
            return "Likely source: Minecraft capture or airborne/non-walkable start";
        }
        return "Likely source: navmesh bake clearance, erosion or local rasterization";
    }

    private void appendQueryDiagnostics(WorldScene.Builder scene) {
        if (diagnostics == null) {
            return;
        }
        boolean rejected = diagnostics.outcome() != NavigationProjectionOutcome.SUCCESS;
        int queryColor = rejected ? PROJECTION_FAILURE_COLOR : PROJECTION_SUCCESS_COLOR;
        scene.marker(diagnostics.start(), queryColor, 0.3F, 2.5F, WorldRenderDepth.ALWAYS_ON_TOP)
                .marker(diagnostics.goal(), GOAL_COLOR, 0.3F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
        if (!rejected) {
            return;
        }
        double horizontal = diagnostics.horizontalProjectionExtent();
        double vertical = diagnostics.verticalProjectionExtent();
        WorldVector start = diagnostics.start();
        scene.box(
                new WorldVector(start.x() - horizontal, start.y() - vertical, start.z() - horizontal),
                new WorldVector(start.x() + horizontal, start.y() + vertical, start.z() + horizontal),
                PROJECTION_FAILURE_COLOR,
                1.5F,
                WorldRenderDepth.ALWAYS_ON_TOP);
        if (playerPosition != null && !playerPosition.equals(start)) {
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
        route = List.of();
        executionSegments = List.of();
        diagnosticTriangles = List.of();
        previousPlayerPosition = null;
        playerPosition = null;
        geometryMinimum = null;
        geometryMaximum = null;
        planningTarget = null;
        diagnostics = null;
        guidance = null;
        actuation = MovementActuation.idle();
        captureProgress = 0.0;
        sceneDirty = true;
    }
}
