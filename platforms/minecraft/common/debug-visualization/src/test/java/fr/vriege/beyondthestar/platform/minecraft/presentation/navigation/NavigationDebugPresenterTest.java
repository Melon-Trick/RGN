package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudText;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldArrow;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldMovingMarker;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPolyline;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldTriangle;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.util.List;
import org.junit.jupiter.api.Test;

final class NavigationDebugPresenterTest {
    @Test
    void projectsNavigationEventsIntoHostIndependentModels() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector goal = new WorldVector(12.0, 64.0, -8.0);

        runtime.publish(new NavigationStatusEvent(
                1L, new NavigationStatus(7L, NavigationPhase.FOLLOWING_PATH, goal, "tracking")));
        runtime.publish(new NavigationRouteEvent(2L, 7L, List.of(WorldVector.ZERO, goal), true));
        runtime.tick(frame(0L, WorldVector.ZERO));
        runtime.publish(new NavigationExecutionPlanEvent(
                3L, 7L, List.of(new MovementPlanSegment(0, WorldVector.ZERO, goal, MovementMode.JUMP))));
        runtime.publish(new MovementGuidanceEvent(
                4L,
                new MovementGuidance(
                        goal, goal, new WorldVector(0.0, 0.0, -0.25), 0.25, 1L, 0, MovementMode.JUMP, true, false)));

        HudText phase = (HudText) presenter.panel().elements().getFirst();
        assertEquals("FOLLOWING PATH  #7", phase.value());
        WorldPolyline route = presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .findFirst()
                .orElseThrow();
        assertEquals(WorldRenderDepth.DEPTH_TESTED, route.depth());
        WorldPolyline executionSegment = presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .filter(polyline -> polyline.color() == 0xFFFFC857)
                .findFirst()
                .orElseThrow();
        assertEquals(WorldRenderDepth.DEPTH_TESTED, executionSegment.depth());
        assertEquals(13, executionSegment.points().size());
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldArrow.class::isInstance));
        assertTrue(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("cross-track 0.25")));
        WorldScene cachedScene = presenter.scene();
        assertSame(cachedScene, presenter.scene());

        runtime.publish(new NavigationQueryDiagnosticsEvent(
                3L,
                new NavigationQueryDiagnostics(
                        7L,
                        WorldVector.ZERO,
                        goal,
                        2.5,
                        3.6,
                        42L,
                        12L,
                        2,
                        1,
                        new float[] {0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F},
                        NavigationProjectionOutcome.START_REJECTED)));

        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldTriangle.class::isInstance));
        assertTrue(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("START REJECTED")));

        assertFalse(presenter.toggle());
        assertTrue(presenter.scene().primitives().isEmpty());
    }

    @Test
    void retainsTickEndpointsForRenderInterpolation() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector first = new WorldVector(1.0, 64.0, 2.0);
        WorldVector second = new WorldVector(2.0, 64.5, 4.0);

        runtime.tick(frame(0L, first));
        runtime.tick(frame(1L, second));

        WorldMovingMarker marker = presenter.scene().primitives().stream()
                .filter(WorldMovingMarker.class::isInstance)
                .map(WorldMovingMarker.class::cast)
                .findFirst()
                .orElseThrow();
        assertEquals(first, marker.previousPosition());
        assertEquals(second, marker.position());
    }

    private static PlayerFrame frame(long tick, WorldVector position) {
        return new PlayerFrame(tick, 0.05F, position, WorldVector.ZERO, 0.0F, 0.0F, true, false, false);
    }
}
