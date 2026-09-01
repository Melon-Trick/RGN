package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import java.util.Optional;

/** Accepts upward transitions reachable by the configured host jump envelope. */
public final class JumpMovementPrimitive extends AbstractMovementPrimitive {
    @Override
    public Optional<MovementEvaluation> evaluate(MovementContext context, MovementSegment segment) {
        double height = segment.heightChange();
        if (height <= context.physics().maximumStepHeight() + context.physics().verticalTolerance()
                || height
                        > context.physics().maximumJumpRise()
                                + context.physics().verticalTolerance()
                || segment.horizontalDistance() > context.physics().maximumJumpDistance()) {
            return Optional.empty();
        }
        return traversal(MovementMode.JUMP, true, false, 1.0F);
    }
}
