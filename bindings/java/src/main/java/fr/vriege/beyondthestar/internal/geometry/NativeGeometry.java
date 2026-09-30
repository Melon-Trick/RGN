package fr.vriege.beyondthestar.internal.geometry;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import java.lang.foreign.Arena;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.StructLayout;
import java.util.ArrayList;
import java.util.List;

/** Shared triangle, primitive and rigid-transform transport. */
public final class NativeGeometry {
    public static final StructLayout INT3 = MemoryLayout.structLayout(JAVA_INT, JAVA_INT, JAVA_INT);

    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeGeometry() {}

    public static MemorySegment writeNavigationShape(Arena arena, NavigationShape config) {
        var target = NativeStructures.structure(arena, Math.toIntExact(NativeAbi.AvoidanceShape.SIZE));
        writeNavigationShape(target, config);
        return target;
    }

    public static void writeNavigationShape(MemorySegment target, NavigationShape config) {
        target.set(JAVA_INT, NativeAbi.AvoidanceShape.TYPE, config.type().nativeValue());
        target.set(JAVA_FLOAT, NativeAbi.AvoidanceShape.RADIUS, config.radius());
        target.set(JAVA_FLOAT, NativeAbi.AvoidanceShape.HALF_HEIGHT, config.halfHeight());
        NativeGeometry.writeVec3(target, NativeAbi.AvoidanceShape.HALF_EXTENTS, config.halfExtents());
        NativeGeometry.writeVec3(target, NativeAbi.AvoidanceShape.FORWARD, config.forward());
        NativeGeometry.writeVec3(target, NativeAbi.AvoidanceShape.UP, config.up());
    }

    public static MemorySegment writeTransform(Arena arena, NavigationTransform value) {
        var out = arena.allocate(NativeAbi.Transform.SIZE, JAVA_FLOAT.byteAlignment());
        writeTransform(out, 0, value.translation(), value.forward(), value.up());
        return out;
    }

    public static void writeTransform(MemorySegment out, long offset, Vec3 translation, Vec3 forward, Vec3 up) {
        NativeGeometry.writeVec3(out, offset + NativeAbi.Transform.TRANSLATION, translation);
        NativeGeometry.writeVec3(out, offset + NativeAbi.Transform.FORWARD, forward);
        NativeGeometry.writeVec3(out, offset + NativeAbi.Transform.UP, up);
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

    public static MemorySegment writeVoxelCoordinates(Arena arena, List<VoxelCoordinate> coordinates) {
        var out = arena.allocate(Math.multiplyExact((long) coordinates.size(), NativeAbi.Size.INT3), 4);
        for (int i = 0; i < coordinates.size(); i++) {
            writeVoxelCoordinate(out, (long) i * NativeAbi.Size.INT3, coordinates.get(i));
        }
        return out;
    }

    public static MemorySegment writeVoxelCoordinate(Arena arena, VoxelCoordinate value) {
        var out = arena.allocate(INT3);
        writeVoxelCoordinate(out, 0, value);
        return out;
    }

    private static void writeVoxelCoordinate(MemorySegment out, long offset, VoxelCoordinate value) {
        out.set(JAVA_INT, offset + NativeAbi.Int3.X, value.x());
        out.set(JAVA_INT, offset + NativeAbi.Int3.Y, value.y());
        out.set(JAVA_INT, offset + NativeAbi.Int3.Z, value.z());
    }

    public static VoxelCoordinate readVoxelCoordinate(MemorySegment source, long offset) {
        return new VoxelCoordinate(
                source.get(JAVA_INT, offset + NativeAbi.Int3.X),
                source.get(JAVA_INT, offset + NativeAbi.Int3.Y),
                source.get(JAVA_INT, offset + NativeAbi.Int3.Z));
    }

    public static List<VoxelCoordinate> readVoxelCoordinates(MemorySegment in, long count) {
        var result = new ArrayList<VoxelCoordinate>(Math.toIntExact(count));
        for (long i = 0; i < count; i++) result.add(readVoxelCoordinate(in, i * NativeAbi.Size.INT3));
        return List.copyOf(result);
    }

    public static List<Vec3> readVec3List(MemorySegment in, long count) {
        var result = new ArrayList<Vec3>(Math.toIntExact(count));
        for (long i = 0; i < count; ++i) result.add(readVec3(in, i * NativeAbi.Size.VEC3));
        return List.copyOf(result);
    }

    public static MemorySegment writeVec3List(Arena arena, List<Vec3> inputs) {
        var data = arena.allocate((long) inputs.size() * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
        for (int i = 0; i < inputs.size(); ++i) writeVec3(data, (long) i * NativeAbi.Size.VEC3, inputs.get(i));
        return data;
    }

    public static void writeBounds(MemorySegment target, long offset, Bounds3 bounds) {
        writeVec3(target, offset + NativeAbi.Aabb.MIN, bounds.min());
        writeVec3(target, offset + NativeAbi.Aabb.MAX, bounds.max());
    }

    public static Bounds3 readBounds(MemorySegment source, long offset) {
        return new Bounds3(
                readVec3(source, offset + NativeAbi.Aabb.MIN), readVec3(source, offset + NativeAbi.Aabb.MAX));
    }

    public static void writeVec3(MemorySegment target, long offset, Vec3 value) {
        target.set(JAVA_FLOAT, offset + NativeAbi.Vec3.X, value.x());
        target.set(JAVA_FLOAT, offset + NativeAbi.Vec3.Y, value.y());
        target.set(JAVA_FLOAT, offset + NativeAbi.Vec3.Z, value.z());
    }

    public static Vec3 readVec3(MemorySegment source, long offset) {
        return new Vec3(
                source.get(JAVA_FLOAT, offset + NativeAbi.Vec3.X),
                source.get(JAVA_FLOAT, offset + NativeAbi.Vec3.Y),
                source.get(JAVA_FLOAT, offset + NativeAbi.Vec3.Z));
    }
}
