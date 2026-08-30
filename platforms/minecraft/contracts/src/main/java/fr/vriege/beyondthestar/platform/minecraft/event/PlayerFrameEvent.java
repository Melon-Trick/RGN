package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import java.util.Objects;

/** Begins one deterministic platform update with a fresh observed player state. */
public record PlayerFrameEvent(long sequence, PlayerFrame frame) implements PlatformEvent {
    public PlayerFrameEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(frame, "frame");
    }
}
