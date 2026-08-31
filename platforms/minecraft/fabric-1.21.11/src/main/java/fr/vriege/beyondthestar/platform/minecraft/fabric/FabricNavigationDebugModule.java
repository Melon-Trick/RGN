package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud.HudPanel;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud.HudPanelRenderer;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.hud.HudTheme;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.world.FabricWorldSceneRenderer;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.fabric.render.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.List;
import java.util.Locale;
import net.fabricmc.fabric.api.client.rendering.v1.hud.HudElementRegistry;
import net.fabricmc.fabric.api.client.rendering.v1.hud.VanillaHudElements;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.GuiGraphics;
import net.minecraft.resources.Identifier;

public final class FabricNavigationDebugModule implements PlatformModule {
    private static final int PRIORITY = -1_000;
    private static final int PANEL_WIDTH = 360;
    private static final int PATH_COLOR = 0xFF29B6F6;
    private static final int GOAL_COLOR = 0xFF66FF66;
    private static final int PLAYER_COLOR = 0xFFFFFFFF;
    private static final int CAPTURE_COLOR = 0x80B388FF;
    private static final int SEGMENT_GOAL_COLOR = 0xFFFFC857;

    private final HudTheme hudTheme = HudTheme.navigation();
    private final HudPanelRenderer hudRenderer = new HudPanelRenderer(hudTheme);

    private NavigationStatus status = NavigationStatus.idle();
    private List<WorldVector> route = List.of();
    private WorldVector playerPosition;
    private WorldVector geometryMinimum;
    private WorldVector geometryMaximum;
    private WorldVector planningTarget;
    private double captureProgress;
    private boolean enabled = true;

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationCaptureProgressEvent.class, PRIORITY, this::onProgress);
        router.subscribe(NavigationGeometryEvent.class, PRIORITY, this::onGeometry);
        router.subscribe(NavigationStatusEvent.class, PRIORITY, (event, publisher) -> status = event.status());
        router.subscribe(NavigationRouteEvent.class, PRIORITY, this::onRoute);
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> clear());
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
        HudElementRegistry.attachElementBefore(
                VanillaHudElements.CHAT,
                Identifier.fromNamespaceAndPath("beyond_the_stars", "navigation_debug"),
                this::renderHud);
        new FabricWorldSceneRenderer(this::worldScene).install();
    }

    public boolean toggle() {
        enabled = !enabled;
        return enabled;
    }

    public boolean setEnabled(boolean value) {
        enabled = value;
        return enabled;
    }

    public boolean enabled() {
        return enabled;
    }

    private void onTarget(NavigationTargetEvent event, EventPublisher publisher) {
        route = List.of();
        geometryMinimum = null;
        geometryMaximum = null;
        planningTarget = null;
        captureProgress = 0.0;
    }

    private void onProgress(NavigationCaptureProgressEvent event, EventPublisher publisher) {
        if (event.requestId() == status.requestId()) {
            captureProgress = event.progress();
        }
    }

    private void onRoute(NavigationRouteEvent event, EventPublisher publisher) {
        if (event.requestId() == status.requestId()) {
            route = event.points();
        }
    }

    private void onGeometry(NavigationGeometryEvent event, EventPublisher publisher) {
        if (event.requestId() != status.requestId()) {
            return;
        }
        WorldGeometry geometry = event.geometry();
        geometryMinimum = geometry.minimum();
        geometryMaximum = geometry.maximum();
        planningTarget = geometry.planningTarget();
    }

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        playerPosition = event.frame().position();
    }

    private void renderHud(GuiGraphics graphics, net.minecraft.client.DeltaTracker deltaTracker) {
        if (!enabled) {
            return;
        }
        Minecraft minecraft = Minecraft.getInstance();
        HudPanel.Builder panel = HudPanel.builder("BeyondTheStars Navigation", phaseColor(status.phase()))
                .text(phaseLabel(), phaseColor(status.phase()))
                .text(targetLabel(), 0xFFB8C7D1)
                .text(diagnosticLabel(), hudTheme.mutedColor());
        if (status.phase() == NavigationPhase.CAPTURING_WORLD) {
            panel.progress(captureProgress, phaseColor(status.phase()));
        }
        hudRenderer.render(graphics, minecraft.font, 8, 8, PANEL_WIDTH, panel.build());
    }

    private WorldScene worldScene() {
        WorldScene.Builder scene = WorldScene.builder();
        if (!enabled) {
            return scene.build();
        }
        if (geometryMinimum != null && geometryMaximum != null) {
            scene.box(geometryMinimum, geometryMaximum, CAPTURE_COLOR, 1.0F, WorldRenderDepth.DEPTH_TESTED);
        }
        if (playerPosition != null) {
            scene.marker(playerPosition, PLAYER_COLOR, 0.2F, 2.0F, WorldRenderDepth.DEPTH_TESTED);
        }
        if (planningTarget != null && !planningTarget.equals(status.target())) {
            scene.marker(planningTarget, SEGMENT_GOAL_COLOR, 0.45F, 2.0F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        if (status.target() != null) {
            scene.marker(status.target(), GOAL_COLOR, 0.55F, 2.5F, WorldRenderDepth.ALWAYS_ON_TOP);
        }
        scene.polyline(route, PATH_COLOR, 3.0F, WorldRenderDepth.ALWAYS_ON_TOP);
        return scene.build();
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

    private void clear() {
        status = NavigationStatus.idle();
        route = List.of();
        geometryMinimum = null;
        geometryMaximum = null;
        planningTarget = null;
        captureProgress = 0.0;
    }
}
