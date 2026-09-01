package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import java.util.Optional;

/** Accepts effectively level route segments. */
public final class WalkMovementPrimitive extends AbstractMovementPrimitive {
    @Override
    public Optional<MovementEvaluation> evaluate(MovementContext context, MovementSegment segment) {
        if (Math.abs(segment.heightChange()) > context.physics().verticalTolerance()) {
            return Optional.empty();
        }
        return traversal(MovementMode.WALK, false, false, 1.0F);
    }
}
