package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Arbitrarily oriented line arrow with a camera-independent head. */
public record WorldArrow(WorldVector start, WorldVector end, int color, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldArrow {
        Objects.requireNonNull(start, "start");
        Objects.requireNonNull(end, "end");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world arrow width must be positive");
        }
    }
}
