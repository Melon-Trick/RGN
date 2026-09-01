package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import java.util.Optional;

/** Extension point that accepts or rejects one directed route segment under host physics. */
public interface MovementPrimitive {
    Optional<MovementEvaluation> evaluate(MovementContext context, MovementSegment segment);
}
