package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import java.util.Objects;

/** Delivers camera-relative axes to the platform-specific input actuator. */
public record MovementActuationEvent(
    long sequence,
    MovementActuation actuation
) implements PlatformEvent {
    public MovementActuationEvent {
        Objects.requireNonNull(actuation, "actuation");
    }
}
