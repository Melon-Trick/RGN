package fr.vriege.beyondthestar.platform.minecraft.event.player;

import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record PlayerFrameEvent(long sequence, PlayerFrame frame) implements PlatformEvent {
    public PlayerFrameEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(frame, "frame");
    }
}
