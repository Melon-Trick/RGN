package fr.vriege.beyondthestar.platform.minecraft.event.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record CameraActuationEvent(long sequence, CameraActuation actuation) implements PlatformEvent {
    public CameraActuationEvent {
        Objects.requireNonNull(actuation, "actuation");
    }
}
