package fr.vriege.beyondthestar.platform.minecraft.contract.player;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerCollisionEnvelope;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

public record PlayerFrame(
        long tick,
        float deltaSeconds,
        WorldVector position,
        WorldVector velocity,
        float yawDegrees,
        float pitchDegrees,
        boolean onGround,
        boolean horizontalCollision,
        boolean verticalCollision,
        PlayerMovementCapabilities movementCapabilities,
        PlayerCollisionEnvelope collisionEnvelope) {
    public PlayerFrame {
        if (tick < 0L) {
            throw new IllegalArgumentException("tick must not be negative");
        }
        if (!Float.isFinite(deltaSeconds) || !(deltaSeconds > 0.0F)) {
            throw new IllegalArgumentException("deltaSeconds must be positive");
        }
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(velocity, "velocity");
        Objects.requireNonNull(movementCapabilities, "movementCapabilities");
        Objects.requireNonNull(collisionEnvelope, "collisionEnvelope");
        if (!Float.isFinite(yawDegrees) || !Float.isFinite(pitchDegrees)) {
            throw new IllegalArgumentException("view angles must be finite");
        }
    }

    public PlayerFrame(
            long tick,
            float deltaSeconds,
            WorldVector position,
            WorldVector velocity,
            float yawDegrees,
            float pitchDegrees,
            boolean onGround,
            boolean horizontalCollision,
            boolean verticalCollision,
            PlayerMovementCapabilities movementCapabilities) {
        this(
                tick,
                deltaSeconds,
                position,
                velocity,
                yawDegrees,
                pitchDegrees,
                onGround,
                horizontalCollision,
                verticalCollision,
                movementCapabilities,
                PlayerCollisionEnvelope.vanilla());
    }

    public PlayerFrame(
            long tick,
            float deltaSeconds,
            WorldVector position,
            WorldVector velocity,
            float yawDegrees,
            float pitchDegrees,
            boolean onGround,
            boolean horizontalCollision,
            boolean verticalCollision) {
        this(
                tick,
                deltaSeconds,
                position,
                velocity,
                yawDegrees,
                pitchDegrees,
                onGround,
                horizontalCollision,
                verticalCollision,
                PlayerMovementCapabilities.vanilla(),
                PlayerCollisionEnvelope.vanilla());
    }
}
