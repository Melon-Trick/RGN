package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import java.util.Objects;

public record MovementIntentEvent(long sequence, MovementIntent intent) implements PlatformEvent {
    public MovementIntentEvent {
        Objects.requireNonNull(intent, "intent");
    }
}
