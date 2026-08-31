package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudText;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPolyline;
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

        HudText phase = (HudText) presenter.panel().elements().getFirst();
        assertEquals("FOLLOWING PATH  #7", phase.value());
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldPolyline.class::isInstance));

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
}
