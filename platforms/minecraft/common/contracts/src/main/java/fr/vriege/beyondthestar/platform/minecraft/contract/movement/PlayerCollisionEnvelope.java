package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import static fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementParameterValidation.requirePositive;

/** Physical space occupied by a host-controlled player. */
public record PlayerCollisionEnvelope(double radius, double height) {
    public PlayerCollisionEnvelope {
        requirePositive(radius, "radius");
        requirePositive(height, "height");
    }

    /** Returns the standing collision envelope used by an unmodified vanilla player. */
    public static PlayerCollisionEnvelope vanilla() {
        return new PlayerCollisionEnvelope(0.3, 1.8);
    }
}
