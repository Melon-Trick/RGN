package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Geometric route edge offered to the movement-primitive registry. */
public record MovementSegment(int index, WorldVector from, WorldVector to) {
    public MovementSegment {
        if (index < 0) {
            throw new IllegalArgumentException("index must not be negative");
        }
        Objects.requireNonNull(from, "from");
        Objects.requireNonNull(to, "to");
        if (from.equals(to)) {
            throw new IllegalArgumentException("movement segment endpoints must differ");
        }
    }

    public double heightChange() {
        return to.y() - from.y();
    }

    public double horizontalDistance() {
        double x = to.x() - from.x();
        double z = to.z() - from.z();
        return Math.sqrt(x * x + z * z);
    }
}
