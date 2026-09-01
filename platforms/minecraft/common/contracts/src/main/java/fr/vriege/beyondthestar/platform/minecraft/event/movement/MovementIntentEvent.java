package fr.vriege.beyondthestar.platform.minecraft.event.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record MovementIntentEvent(long sequence, MovementIntent intent) implements PlatformEvent {
    public MovementIntentEvent {
        Objects.requireNonNull(intent, "intent");
    }
}
