package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import java.util.Optional;

/** Accepts downward transitions inside the configured survivable fall envelope. */
public final class FallMovementPrimitive extends AbstractMovementPrimitive {
    @Override
    public Optional<MovementEvaluation> evaluate(MovementContext context, MovementSegment segment) {
        double drop = -segment.heightChange();
        if (drop <= context.physics().maximumStepHeight() + context.physics().verticalTolerance()
                || drop
                        > context.physics().maximumFallDistance()
                                + context.physics().verticalTolerance()) {
            return Optional.empty();
        }
        return traversal(MovementMode.FALL, false, false, 0.8F);
    }
}
