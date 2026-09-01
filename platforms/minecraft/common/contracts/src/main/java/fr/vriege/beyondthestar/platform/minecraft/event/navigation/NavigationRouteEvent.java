package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.List;
import java.util.Objects;

public record NavigationRouteEvent(long sequence, long requestId, List<WorldVector> points, boolean finalTarget)
        implements PlatformEvent {
    public NavigationRouteEvent {
        points = List.copyOf(Objects.requireNonNull(points, "points"));
        if (points.isEmpty()) {
            throw new IllegalArgumentException("route must contain at least one point");
        }
    }
}
