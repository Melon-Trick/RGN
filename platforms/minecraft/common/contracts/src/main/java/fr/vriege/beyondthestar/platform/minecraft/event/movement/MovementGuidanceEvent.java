package fr.vriege.beyondthestar.platform.minecraft.event.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

/** Publishes the path follower's measurable steering state for diagnostics and policies. */
public record MovementGuidanceEvent(long sequence, MovementGuidance guidance) implements PlatformEvent {
    public MovementGuidanceEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(guidance, "guidance");
    }
}
