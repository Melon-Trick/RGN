package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Arbitrarily oriented world-space line segment. */
public record WorldLine(WorldVector start, WorldVector end, int color, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldLine {
        Objects.requireNonNull(start, "start");
        Objects.requireNonNull(end, "end");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world line width must be positive");
        }
    }
}
