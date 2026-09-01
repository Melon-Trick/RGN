package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;
import java.util.Objects;

/**
 * One convex Detour polygon with query-state annotations.
 *
 * @param vertices ordered world-space polygon boundary
 * @param reference opaque Detour polygon reference useful for report correlation
 * @param area Detour area identifier
 * @param explored whether the last query closed this polygon
 * @param corridor whether the final corridor contains this polygon
 * @param start whether this is the projected start polygon
 * @param goal whether this is the projected goal polygon
 * @param frontier whether this explored polygon touches an unexplored neighbour
 */
public record GroundDebugPolygon(
        List<Vec3> vertices,
        long reference,
        int area,
        boolean explored,
        boolean corridor,
        boolean start,
        boolean goal,
        boolean frontier) {
    /** Defensively copies the ordered polygon boundary. */
    public GroundDebugPolygon {
        vertices = List.copyOf(Objects.requireNonNull(vertices, "vertices"));
        if (vertices.size() < 3 || vertices.size() > 6) {
            throw new IllegalArgumentException("ground debug polygon requires three to six vertices");
        }
    }
}
