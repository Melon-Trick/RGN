package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Point marker whose tick positions can be interpolated by a host renderer. */
public record WorldMovingMarker(
        WorldVector previousPosition,
        WorldVector position,
        int color,
        float radius,
        float width,
        WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldMovingMarker {
        Objects.requireNonNull(previousPosition, "previousPosition");
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(radius) || radius <= 0.0F || !Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world moving marker dimensions must be positive");
        }
    }
}
