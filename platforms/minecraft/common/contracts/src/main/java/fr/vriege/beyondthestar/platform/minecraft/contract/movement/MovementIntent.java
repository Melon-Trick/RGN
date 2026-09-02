package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

public record MovementIntent(
        WorldVector worldDirection,
        WorldVector cameraSupportDirection,
        float normalizedSpeed,
        boolean jump,
        boolean sprint,
        boolean crouch,
        boolean active) {
    public MovementIntent {
        Objects.requireNonNull(worldDirection, "worldDirection");
        Objects.requireNonNull(cameraSupportDirection, "cameraSupportDirection");
        if (!Float.isFinite(normalizedSpeed) || normalizedSpeed < 0.0F || normalizedSpeed > 1.0F) {
            throw new IllegalArgumentException("normalizedSpeed must be between zero and one");
        }
    }

    /** Keeps source compatibility for callers whose camera follows the horizontal travel vector. */
    public MovementIntent(
            WorldVector worldDirection,
            float normalizedSpeed,
            boolean jump,
            boolean sprint,
            boolean crouch,
            boolean active) {
        this(worldDirection, worldDirection, normalizedSpeed, jump, sprint, crouch, active);
    }

    public static MovementIntent idle() {
        return new MovementIntent(WorldVector.ZERO, WorldVector.ZERO, 0.0F, false, false, false, false);
    }
}
