package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record NavigationStatusEvent(long sequence, NavigationStatus status) implements PlatformEvent {
    public NavigationStatusEvent {
        Objects.requireNonNull(status, "status");
    }
}
