package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.List;
import java.util.Objects;

/** Display samples of one native span or explicit departure; never a host execution controller. */
public record MovementPlanSegment(int index, List<WorldVector> points, MovementMode mode, boolean curveSamples) {
    public MovementPlanSegment {
        if (index < 0) {
            throw new IllegalArgumentException("index must not be negative");
        }
        points = List.copyOf(points);
        Objects.requireNonNull(mode, "mode");
        if (points.size() < 2) {
            throw new IllegalArgumentException("a displayed span needs at least two points");
        }
    }

    /** Endpoint-only departures are not evidence of an intermediate ballistic trajectory. */
    public MovementPlanSegment(int index, WorldVector from, WorldVector to, MovementMode mode) {
        this(index, List.of(from, to), mode, false);
    }

    public MovementPlanSegment(int index, List<WorldVector> points, MovementMode mode) {
        this(index, points, mode, false);
    }

    public WorldVector from() {
        return points.getFirst();
    }

    public WorldVector to() {
        return points.getLast();
    }
}
