package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Immutable, physically classified edge of a host-executable navigation route. */
public record MovementPlanSegment(int index, WorldVector from, WorldVector to, MovementMode mode) {
    public MovementPlanSegment {
        if (index < 0) {
            throw new IllegalArgumentException("index must not be negative");
        }
        Objects.requireNonNull(from, "from");
        Objects.requireNonNull(to, "to");
        Objects.requireNonNull(mode, "mode");
        if (from.equals(to)) {
            throw new IllegalArgumentException("movement segment endpoints must differ");
        }
    }
}
