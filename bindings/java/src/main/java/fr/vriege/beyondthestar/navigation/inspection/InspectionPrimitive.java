package fr.vriege.beyondthestar.navigation.inspection;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;
import java.util.Objects;

/**
 * Native geometry in world coordinates, independent of the renderer.
 * @param kind geometry type
 * @param layer semantic layer
 * @param reference identity within the source
 * @param source native build identity
 * @param region source-scoped region identifier
 * @param points one to eight points; box corners use xyz-bit order
 */
public record InspectionPrimitive(
        Kind kind, InspectionLayer layer, long reference, long source, long region, List<Vec3> points) {
    /** Geometry supported by the shared inspection renderer. */
    public enum Kind {
        /** One vertex. */
        POINT,
        /** Two endpoints. */
        LINE,
        /** Three vertices. */
        TRIANGLE,
        /** Eight corners, preserving rotated boxes. */
        BOX
    }
    /** Copies and validates primitive geometry. */
    public InspectionPrimitive {
        Objects.requireNonNull(kind, "kind");
        Objects.requireNonNull(layer, "layer");
        points = List.copyOf(points);
        int count = kind == Kind.BOX ? 8 : kind.ordinal() + 1;
        if (points.size() != count) throw new IllegalArgumentException("primitive point count");
    }
}
