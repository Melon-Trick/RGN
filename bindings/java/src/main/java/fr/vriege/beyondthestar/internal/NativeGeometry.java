package fr.vriege.beyondthestar.internal;

import fr.vriege.beyondthestar.geometry.TriangleMesh;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared packed triangle transport. */
public final class NativeGeometry {
    private NativeGeometry() {}

    public static MemorySegment writeTriangles(Arena arena, TriangleMesh geometry) {
        float[] coordinates = geometry.coordinates();
        if (coordinates.length == 0) {
            return MemorySegment.NULL;
        }
        MemorySegment triangles = arena.allocate((long) coordinates.length * Float.BYTES, Float.BYTES);
        triangles.copyFrom(MemorySegment.ofArray(coordinates));
        return triangles;
    }
}
