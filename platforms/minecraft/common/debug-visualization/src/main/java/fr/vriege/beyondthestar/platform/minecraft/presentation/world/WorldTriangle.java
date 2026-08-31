package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import java.util.Objects;

/** Wireframe world-space triangle used for bounded geometry diagnostics. */
public record WorldTriangle(WorldVector a, WorldVector b, WorldVector c, int color, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldTriangle {
        Objects.requireNonNull(a, "a");
        Objects.requireNonNull(b, "b");
        Objects.requireNonNull(c, "c");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world triangle width must be positive");
        }
    }
}
