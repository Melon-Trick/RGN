package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraIntent;
import java.util.Objects;

public record CameraIntentEvent(long sequence, CameraIntent intent) implements PlatformEvent {
    public CameraIntentEvent {
        Objects.requireNonNull(intent, "intent");
    }
}
