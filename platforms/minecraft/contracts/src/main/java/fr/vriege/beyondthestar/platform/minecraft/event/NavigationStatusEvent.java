package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import java.util.Objects;

public record NavigationStatusEvent(long sequence, NavigationStatus status)
    implements PlatformEvent {
    public NavigationStatusEvent {
        Objects.requireNonNull(status, "status");
    }
}
