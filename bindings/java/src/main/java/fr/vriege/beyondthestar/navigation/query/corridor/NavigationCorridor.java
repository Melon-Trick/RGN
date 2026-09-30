package fr.vriege.beyondthestar.navigation.query.corridor;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/**
 * Query-owned selected geometry, independent of debug traces and provider/Engine lifetime.
 * Reads copy bounded pages with one native call per page, not one per primitive. Vertex and
 * triangle pages use flat arrays to avoid per-element objects. All returned data survive close.
 * Concurrent reads are permitted, but callers must not close a capture concurrently with readers.
 * No fitting, filtering or reconstruction is performed in Java.
 */
@SuppressWarnings("exports")
public final class NavigationCorridor extends NativeResource {
    /**
     * Infrastructure constructor for an owned native capture.
     * @param functions resolved native dispatch
     * @param handle owned capture
     * @hidden
     */
    public NavigationCorridor(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /**
     * Reads the snapshot description without materializing its geometry.
     * @return immutable topology, source and baked-body metadata
     */
    public NavigationCorridorInfo info() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.CORRIDOR_INFO);
            nativeFunctions().path().corridorInfo(handle(), info);
            return new NavigationCorridorInfo(
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.DOMAIN),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.SOURCE),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.FIRST_PATH_POINT),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.LAST_PATH_POINT),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.VERTEX_COUNT),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.TRIANGLE_COUNT),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.CELL_COUNT),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.STORAGE_BYTES),
                    info.get(JAVA_FLOAT, NativeAbi.CorridorInfo.BAKED_AGENT_RADIUS),
                    info.get(JAVA_FLOAT, NativeAbi.CorridorInfo.BAKED_AGENT_HEIGHT),
                    info.get(JAVA_FLOAT, NativeAbi.CorridorInfo.BAKED_VERTICAL_RESOLUTION),
                    CorridorGeometry.fromNative(info.get(JAVA_INT, NativeAbi.CorridorInfo.GEOMETRY)),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.REVISION),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.REFERENCE_FRAME),
                    info.get(JAVA_LONG, NativeAbi.CorridorInfo.FRAME_REVISION));
        }
    }

    /**
     * Bulk reads packed XYZ vertices in native coordinates.
     * @param first first vertex index
     * @param count number of vertices to copy
     * @return new flat array of exactly count times three floats
     */
    public float[] vertices(long first, int count) {
        requirePage(first, count);
        Math.multiplyExact(count, 3);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate((long) count * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
            nativeFunctions().path().corridorCopyVertices(handle(), first, count, data);
            return data.toArray(JAVA_FLOAT);
        }
    }

    /**
     * Bulk reads triangle indices into the complete snapshot vertex buffer.
     * @param first first triangle index
     * @param count number of triangles to copy
     * @return new flat array of exactly count times three indices
     */
    public long[] triangles(long first, int count) {
        requirePage(first, count);
        Math.multiplyExact(count, 3);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data =
                    arena.allocate((long) count * NativeAbi.Size.CORRIDOR_TRIANGLE, JAVA_LONG.byteAlignment());
            nativeFunctions().path().corridorCopyTriangles(handle(), first, count, data);
            return data.toArray(JAVA_LONG);
        }
    }

    /**
     * Bulk reads cells in query order, preserving explicit transition cells.
     * @param first first cell index
     * @param count number of cells to copy
     * @return immutable cell records whose ranges address the complete snapshot
     */
    public List<NavigationCorridorCell> cells(long first, int count) {
        requirePage(first, count);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = arena.allocate((long) count * NativeAbi.Size.CORRIDOR_CELL, JAVA_LONG.byteAlignment());
            nativeFunctions().path().corridorCopyCells(handle(), first, count, data);
            ArrayList<NavigationCorridorCell> result = new ArrayList<>(count);
            for (int index = 0; index < count; ++index) {
                long base = (long) index * NativeAbi.Size.CORRIDOR_CELL;
                result.add(new NavigationCorridorCell(
                        data.get(JAVA_LONG, base + NativeAbi.CorridorCell.REFERENCE),
                        data.get(JAVA_LONG, base + NativeAbi.CorridorCell.FIRST_VERTEX),
                        data.get(JAVA_LONG, base + NativeAbi.CorridorCell.BOUNDARY_VERTEX_COUNT),
                        data.get(JAVA_LONG, base + NativeAbi.CorridorCell.VERTEX_COUNT),
                        data.get(JAVA_LONG, base + NativeAbi.CorridorCell.FIRST_TRIANGLE),
                        data.get(JAVA_LONG, base + NativeAbi.CorridorCell.TRIANGLE_COUNT),
                        data.get(JAVA_INT, base + NativeAbi.CorridorCell.TRANSITION) != 0));
            }
            return List.copyOf(result);
        }
    }

    private static void requirePage(long first, int count) {
        if (first < 0 || count < 0) {
            throw new IndexOutOfBoundsException("page first and count must be nonnegative");
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().path().corridorDestroy(current);
    }
}
