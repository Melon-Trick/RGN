package fr.vriege.beyondthestar.platform.minecraft.fabric.render.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import java.util.Objects;

/** Camera-independent point marker with a world-space radius. */
public record WorldMarker(WorldVector position, int color, float radius, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldMarker {
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(radius) || radius <= 0.0F || !Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world marker dimensions must be positive");
        }
    }
}
