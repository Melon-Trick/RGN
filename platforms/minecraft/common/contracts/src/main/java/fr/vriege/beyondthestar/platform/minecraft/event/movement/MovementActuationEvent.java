package fr.vriege.beyondthestar.platform.minecraft.event.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record MovementActuationEvent(long sequence, MovementActuation actuation) implements PlatformEvent {
    public MovementActuationEvent {
        Objects.requireNonNull(actuation, "actuation");
    }
}
