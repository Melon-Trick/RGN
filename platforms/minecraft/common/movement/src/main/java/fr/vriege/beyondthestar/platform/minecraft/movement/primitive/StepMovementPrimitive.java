package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import java.util.Optional;

/** Accepts directed height changes handled by Minecraft's ordinary stepping physics. */
public final class StepMovementPrimitive extends AbstractMovementPrimitive {
    @Override
    public Optional<MovementEvaluation> evaluate(MovementContext context, MovementSegment segment) {
        double height = segment.heightChange();
        double magnitude = Math.abs(height);
        if (magnitude <= context.physics().verticalTolerance()
                || magnitude
                        > context.physics().maximumStepHeight()
                                + context.physics().verticalTolerance()) {
            return Optional.empty();
        }
        MovementMode mode = height > 0.0 ? MovementMode.STEP_UP : MovementMode.STEP_DOWN;
        return traversal(mode, false, false, 0.85F);
    }
}
