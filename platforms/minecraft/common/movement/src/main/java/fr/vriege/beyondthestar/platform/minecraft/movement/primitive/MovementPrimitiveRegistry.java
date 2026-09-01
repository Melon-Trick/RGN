package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import java.util.List;
import java.util.Objects;
import java.util.Optional;

/** Ordered, immutable movement-extension registry used to compile host-executable routes. */
public final class MovementPrimitiveRegistry {
    private final List<MovementPrimitive> primitives;

    public MovementPrimitiveRegistry(List<? extends MovementPrimitive> primitives) {
        this.primitives = List.copyOf(Objects.requireNonNull(primitives, "primitives"));
        if (this.primitives.isEmpty()) {
            throw new IllegalArgumentException("at least one movement primitive is required");
        }
    }

    /** Returns the standard vanilla ground traversal registry. */
    public static MovementPrimitiveRegistry vanillaGround() {
        return new MovementPrimitiveRegistry(List.of(
                new WalkMovementPrimitive(),
                new StepMovementPrimitive(),
                new JumpMovementPrimitive(),
                new FallMovementPrimitive()));
    }

    public Optional<MovementEvaluation> evaluate(MovementContext context, MovementSegment segment) {
        Objects.requireNonNull(context, "context");
        Objects.requireNonNull(segment, "segment");
        for (MovementPrimitive primitive : primitives) {
            Optional<MovementEvaluation> result = primitive.evaluate(context, segment);
            if (result.isPresent()) {
                return result;
            }
        }
        return Optional.empty();
    }
}
