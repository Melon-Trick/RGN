package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.List;
import java.util.Objects;

/** Ordered any-angle path rendered as connected world-space segments. */
public record WorldPolyline(List<WorldVector> points, int color, float width, WorldRenderDepth depth)
        implements WorldPrimitive {
    public WorldPolyline {
        points = List.copyOf(points);
        Objects.requireNonNull(depth, "depth");
        if (points.size() < 2 || points.stream().anyMatch(Objects::isNull)) {
            throw new IllegalArgumentException("world polyline requires at least two points");
        }
        if (!Float.isFinite(width) || width <= 0.0F) {
            throw new IllegalArgumentException("world polyline width must be positive");
        }
    }
}
