package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record NavigationGeometryEvent(long sequence, long requestId, WorldGeometry geometry) implements PlatformEvent {
    public NavigationGeometryEvent {
        Objects.requireNonNull(geometry, "geometry");
    }
}
