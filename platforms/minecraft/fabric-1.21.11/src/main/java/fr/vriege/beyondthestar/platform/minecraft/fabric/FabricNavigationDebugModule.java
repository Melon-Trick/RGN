package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStopEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.List;
import java.util.Locale;
import net.fabricmc.fabric.api.client.rendering.v1.hud.HudElementRegistry;
import net.fabricmc.fabric.api.client.rendering.v1.hud.VanillaHudElements;
import net.minecraft.client.Minecraft;
import net.minecraft.client.gui.GuiGraphics;
import net.minecraft.core.particles.DustParticleOptions;
import net.minecraft.resources.Identifier;

public final class FabricNavigationDebugModule implements PlatformModule {
    private static final int PRIORITY = -1_000;
    private static final int PANEL_WIDTH = 280;
    private static final int PANEL_HEIGHT = 74;
    private static final int PATH_COLOR = 0x29B6F6;
    private static final int GOAL_COLOR = 0x66FF66;
    private static final double MAX_PARTICLE_DISTANCE_SQUARED = 128.0 * 128.0;
    private static final DustParticleOptions PATH_PARTICLE = new DustParticleOptions(PATH_COLOR, 0.7F);
    private static final DustParticleOptions GOAL_PARTICLE = new DustParticleOptions(GOAL_COLOR, 1.1F);

    private NavigationStatus status = NavigationStatus.idle();
    private List<WorldVector> route = List.of();
    private double captureProgress;
    private boolean enabled = true;

    @Override
    public void install(EventRouter router) {
        router.subscribe(NavigationTargetEvent.class, PRIORITY, this::onTarget);
        router.subscribe(NavigationCaptureProgressEvent.class, PRIORITY, this::onProgress);
        router.subscribe(NavigationStatusEvent.class, PRIORITY, (event, publisher) -> status = event.status());
        router.subscribe(NavigationRouteEvent.class, PRIORITY, this::onRoute);
        router.subscribe(NavigationStopEvent.class, PRIORITY, (event, publisher) -> clear());
        router.subscribe(PlayerFrameEvent.class, PRIORITY, this::onFrame);
        HudElementRegistry.attachElementBefore(
                VanillaHudElements.CHAT,
                Identifier.fromNamespaceAndPath("beyond_the_stars", "navigation_debug"),
                this::renderHud);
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

    private void onFrame(PlayerFrameEvent event, EventPublisher publisher) {
        if (!enabled || event.frame().tick() % 5L != 0L) {
            return;
        }
        renderParticles(event.frame().position());
    }

    private void renderParticles(WorldVector player) {
        Minecraft minecraft = Minecraft.getInstance();
        if (minecraft.level == null) {
            return;
        }
        for (int index = 1; index < route.size(); ++index) {
            WorldVector start = route.get(index - 1);
            WorldVector end = route.get(index);
            double length = Math.sqrt(end.subtract(start).lengthSquared());
            int samples = Math.clamp((int) Math.ceil(length), 1, 24);
            for (int sample = 0; sample <= samples; ++sample) {
                double alpha = (double) sample / samples;
                WorldVector point = start.add(end.subtract(start).multiply(alpha));
                if (point.subtract(player).lengthSquared() <= MAX_PARTICLE_DISTANCE_SQUARED) {
                    minecraft.level.addParticle(PATH_PARTICLE, point.x(), point.y() + 0.15, point.z(), 0.0, 0.0, 0.0);
                }
            }
        }
        WorldVector target = status.target();
        if (target != null && target.subtract(player).lengthSquared() <= MAX_PARTICLE_DISTANCE_SQUARED) {
            for (int index = 0; index < 8; ++index) {
                double angle = index * Math.PI / 4.0;
                minecraft.level.addParticle(
                        GOAL_PARTICLE,
                        target.x() + Math.cos(angle) * 0.45,
                        target.y() + 0.15 + (index % 2) * 0.6,
                        target.z() + Math.sin(angle) * 0.45,
                        0.0,
                        0.0,
                        0.0);
            }
        }
    }

    private void renderHud(GuiGraphics graphics, net.minecraft.client.DeltaTracker deltaTracker) {
        if (!enabled) {
            return;
        }
        Minecraft minecraft = Minecraft.getInstance();
        int left = 8;
        int top = 8;
        graphics.fill(left, top, left + PANEL_WIDTH, top + PANEL_HEIGHT, 0xCC101820);
        graphics.fill(left, top, left + 3, top + PANEL_HEIGHT, phaseColor(status.phase()));
        graphics.drawString(minecraft.font, "BeyondTheStars Navigation", left + 10, top + 8, 0xFFF4F7FA, false);
        graphics.drawString(minecraft.font, phaseLabel(), left + 10, top + 22, phaseColor(status.phase()), false);
        graphics.drawString(minecraft.font, targetLabel(), left + 10, top + 36, 0xFFB8C7D1, false);
        graphics.drawString(minecraft.font, diagnosticLabel(), left + 10, top + 50, 0xFF8295A1, false);
        if (status.phase() == NavigationPhase.CAPTURING_WORLD) {
            int width = PANEL_WIDTH - 20;
            graphics.fill(left + 10, top + 65, left + 10 + width, top + 68, 0xFF273640);
            graphics.fill(
                    left + 10,
                    top + 65,
                    left + 10 + (int) Math.round(width * captureProgress),
                    top + 68,
                    phaseColor(status.phase()));
        }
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
        captureProgress = 0.0;
    }
}
