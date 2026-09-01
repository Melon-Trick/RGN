package fr.vriege.beyondthestar.platform.minecraft.event.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record CameraIntentEvent(long sequence, CameraIntent intent) implements PlatformEvent {
    public CameraIntentEvent {
        Objects.requireNonNull(intent, "intent");
    }
}
