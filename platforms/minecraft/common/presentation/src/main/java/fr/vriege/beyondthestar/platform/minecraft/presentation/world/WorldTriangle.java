package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Translucent world-space triangle with an independent diagnostic outline. */
public record WorldTriangle(
        WorldVector a, WorldVector b, WorldVector c, int color, int fillColor, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldTriangle(WorldVector a, WorldVector b, WorldVector c, int color, float width, WorldRenderDepth depth) {
        this(a, b, c, color, translucent(color, 0x20), width, depth);
    }

    public WorldTriangle {
        Objects.requireNonNull(a, "a");
        Objects.requireNonNull(b, "b");
        Objects.requireNonNull(c, "c");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world triangle width must be positive");
        }
    }

    private static int translucent(int color, int alpha) {
        return (alpha << 24) | (color & 0x00FFFFFF);
    }
}
