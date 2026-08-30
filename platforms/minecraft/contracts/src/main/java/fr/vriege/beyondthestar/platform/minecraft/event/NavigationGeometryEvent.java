package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldGeometry;
import java.util.Objects;

public record NavigationGeometryEvent(long sequence, long requestId, WorldGeometry geometry)
    implements PlatformEvent {
    public NavigationGeometryEvent {
        Objects.requireNonNull(geometry, "geometry");
    }
}
