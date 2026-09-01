package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Axis-aligned world-space translucent volume with an independent outline. */
public record WorldBox(
        WorldVector minimum, WorldVector maximum, int color, int fillColor, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldBox(WorldVector minimum, WorldVector maximum, int color, float width, WorldRenderDepth depth) {
        this(minimum, maximum, color, translucent(color, 0x28), width, depth);
    }

    public WorldBox {
        Objects.requireNonNull(minimum, "minimum");
        Objects.requireNonNull(maximum, "maximum");
        Objects.requireNonNull(depth, "depth");
        if (!Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world box width must be positive");
        }
        if (minimum.x() > maximum.x() || minimum.y() > maximum.y() || minimum.z() > maximum.z()) {
            throw new IllegalArgumentException("world box bounds are inverted");
        }
    }

    private static int translucent(int color, int alpha) {
        return (alpha << 24) | (color & 0x00FFFFFF);
    }
}
