package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared triangle, primitive and rigid-transform transport. */
public final class NativeGeometry {
    private NativeGeometry() {}

    public static MemorySegment writeNavigationShape(Arena arena, NavigationShape config) {
        var target = NativeMemory.structure(arena, Math.toIntExact(NativeAbi.AvoidanceShape.SIZE));
        writeNavigationShape(target, config);
        return target;
    }

    public static void writeNavigationShape(MemorySegment target, NavigationShape config) {
        target.set(JAVA_INT, NativeAbi.AvoidanceShape.TYPE, config.type().nativeValue());
        target.set(JAVA_FLOAT, NativeAbi.AvoidanceShape.RADIUS, config.radius());
        target.set(JAVA_FLOAT, NativeAbi.AvoidanceShape.HALF_HEIGHT, config.halfHeight());
        NativeMemory.writeVec3(target, NativeAbi.AvoidanceShape.HALF_EXTENTS, config.halfExtents());
        NativeMemory.writeVec3(target, NativeAbi.AvoidanceShape.FORWARD, config.forward());
        NativeMemory.writeVec3(target, NativeAbi.AvoidanceShape.UP, config.up());
    }

    public static MemorySegment writeTransform(Arena arena, NavigationTransform value) {
        var out = arena.allocate(NativeAbi.Transform.SIZE, JAVA_FLOAT.byteAlignment());
        writeTransform(out, 0, value.translation(), value.forward(), value.up());
        return out;
    }

    public static void writeTransform(MemorySegment out, long offset, Vec3 translation, Vec3 forward, Vec3 up) {
        NativeMemory.writeVec3(out, offset + NativeAbi.Transform.TRANSLATION, translation);
        NativeMemory.writeVec3(out, offset + NativeAbi.Transform.FORWARD, forward);
        NativeMemory.writeVec3(out, offset + NativeAbi.Transform.UP, up);
    }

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
