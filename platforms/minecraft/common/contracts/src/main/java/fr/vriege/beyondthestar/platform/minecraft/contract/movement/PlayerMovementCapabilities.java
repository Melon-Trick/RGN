package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import static fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementParameterValidation.requireNonnegative;
import static fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementParameterValidation.requirePositive;

/** Runtime movement attributes supplied by the host for path compilation and execution. */
public record PlayerMovementCapabilities(
        double stepHeight, double jumpVelocity, double gravity, double movementSpeed, double safeFallDistance) {
    public PlayerMovementCapabilities {
        requireNonnegative(stepHeight, "stepHeight");
        requireNonnegative(jumpVelocity, "jumpVelocity");
        requirePositive(gravity, "gravity");
        requireNonnegative(movementSpeed, "movementSpeed");
        requireNonnegative(safeFallDistance, "safeFallDistance");
    }

    public static PlayerMovementCapabilities vanilla() {
        return new PlayerMovementCapabilities(0.6, 0.42, 0.08, 0.1, 3.0);
    }
}
