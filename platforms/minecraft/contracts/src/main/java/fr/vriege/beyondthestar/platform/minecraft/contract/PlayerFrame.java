package fr.vriege.beyondthestar.platform.minecraft.contract;

import java.util.Objects;

/** Complete player observation captured atomically at the beginning of one client tick. */
public record PlayerFrame(
    long tick,
    float deltaSeconds,
    WorldVector position,
    WorldVector velocity,
    float yawDegrees,
    float pitchDegrees,
    boolean onGround,
    boolean horizontalCollision,
    boolean verticalCollision
) {
    public PlayerFrame {
        if (tick < 0L) {
            throw new IllegalArgumentException("tick must not be negative");
        }
        if (!Float.isFinite(deltaSeconds) || !(deltaSeconds > 0.0F)) {
            throw new IllegalArgumentException("deltaSeconds must be positive");
        }
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(velocity, "velocity");
        if (!Float.isFinite(yawDegrees) || !Float.isFinite(pitchDegrees)) {
            throw new IllegalArgumentException("view angles must be finite");
        }
    }
}
