package fr.vriege.beyondthestar.platform.minecraft.world.block;

import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record BlockDeltaEvent(long sequence, BlockDeltaBatch delta) implements PlatformEvent {
    public BlockDeltaEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(delta, "delta");
    }
}
