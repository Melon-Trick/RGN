package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraActuation;
import java.util.Objects;

/** Delivers smoothed view angles to the platform-specific camera actuator. */
public record CameraActuationEvent(
    long sequence,
    CameraActuation actuation
) implements PlatformEvent {
    public CameraActuationEvent {
        Objects.requireNonNull(actuation, "actuation");
    }
}
