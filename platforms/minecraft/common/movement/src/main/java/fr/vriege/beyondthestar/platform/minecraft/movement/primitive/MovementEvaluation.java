package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import java.util.Objects;

/** Executable host movement selected for one geometric segment. */
public record MovementEvaluation(MovementMode mode, boolean jump, boolean crouch, float speedMultiplier) {
    public MovementEvaluation {
        Objects.requireNonNull(mode, "mode");
        if (!Float.isFinite(speedMultiplier) || speedMultiplier <= 0.0F || speedMultiplier > 1.0F) {
            throw new IllegalArgumentException("speedMultiplier must be in (0, 1]");
        }
    }
}
