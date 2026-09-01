package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import java.util.Optional;

/** Shared construction helpers for stateless movement primitives. */
public abstract class AbstractMovementPrimitive implements MovementPrimitive {
    protected static Optional<MovementEvaluation> traversal(
            MovementMode mode, boolean jump, boolean crouch, float speedMultiplier) {
        return Optional.of(new MovementEvaluation(mode, jump, crouch, speedMultiplier));
    }
}
