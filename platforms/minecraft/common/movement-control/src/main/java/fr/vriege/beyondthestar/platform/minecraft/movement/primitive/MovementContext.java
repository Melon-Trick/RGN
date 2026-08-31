package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

import java.util.Objects;

/** Immutable inputs shared by movement primitives while compiling one route. */
public record MovementContext(MovementPhysics physics) {
    public MovementContext {
        Objects.requireNonNull(physics, "physics");
    }
}
