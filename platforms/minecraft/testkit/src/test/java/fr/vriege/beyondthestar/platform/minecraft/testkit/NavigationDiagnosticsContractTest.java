package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationCaptureProgressEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.NavigationRouteEvent;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

final class NavigationDiagnosticsContractTest {
    @Test
    void routeOwnsAnImmutableCopyOfItsPoints() {
        List<WorldVector> source = new ArrayList<>();
        source.add(WorldVector.ZERO);
        NavigationRouteEvent event = new NavigationRouteEvent(1L, 2L, source, true);

        source.add(new WorldVector(1.0, 2.0, 3.0));

        assertEquals(List.of(WorldVector.ZERO), event.points());
        assertThrows(UnsupportedOperationException.class,
            () -> event.points().add(new WorldVector(4.0, 5.0, 6.0)));
    }

    @Test
    void captureProgressRejectsInvalidDiagnostics() {
        assertThrows(IllegalArgumentException.class,
            () -> new NavigationCaptureProgressEvent(1L, 2L, -0.01, 0L));
        assertThrows(IllegalArgumentException.class,
            () -> new NavigationCaptureProgressEvent(1L, 2L, 0.5, -1L));
    }
}
