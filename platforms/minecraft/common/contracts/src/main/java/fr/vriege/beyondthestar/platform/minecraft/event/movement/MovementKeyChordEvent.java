package fr.vriege.beyondthestar.platform.minecraft.event.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

/** Publishes the explicit digital ZQSD chord selected independently from analog movement. */
public record MovementKeyChordEvent(long sequence, MovementKeyChord chord) implements PlatformEvent {
    public MovementKeyChordEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(chord, "chord");
    }
}
