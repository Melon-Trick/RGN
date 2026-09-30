package fr.vriege.beyondthestar.navigation.query;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.query.path.NativePathData;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridor;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/**
 * Owned discrete result of a synchronous or asynchronous path query.
 *
 * <p>A path contains positions plus direction, facing, clearance and recommended-speed metadata.
 * It is independent of the query handle that produced it, but it represents the navigation state
 * at query time. The SDK does not silently revalidate old paths after geometry changes.</p>
 *
 * <p>Reading individual points is safe for ordinary consumption. The convenience list conversion
 * performs one native boundary crossing per point; latency-sensitive integrations should cache the
 * result or use a future bulk-copy API instead of rebuilding it every frame.</p>
 */
@SuppressWarnings("exports")
public final class NavigationPath extends NativeResource {
    /** Samples geometric arc distance with an explicit output quota. This interpolates action
     * spans too and does not certify physical execution. Float coordinates can repeat when
     * spacing is smaller than their representable resolution.
     * @param spacing positive finite distance between samples
     * @param maximumSamples output admission quota, including endpoints
     * @return immutable positions
     * @throws NativeException if the quota cannot admit the complete result */
    public List<Vec3> sample(float spacing, long maximumSamples) {
        if (!Float.isFinite(spacing) || spacing <= 0 || maximumSamples < 0)
            throw new IllegalArgumentException("invalid sampling limits");
        return withBorrowedHandle(path -> {
            try (var arena = Arena.ofConfined()) {
                var samples = nativeFunctions().path().pathSample(path, spacing, maximumSamples, arena);
                try {
                    var count = arena.allocate(JAVA_LONG);
                    nativeFunctions().path().pathSamplesCount(samples, count);
                    int size = Math.toIntExact(count.get(JAVA_LONG, 0));
                    var output = arena.allocate((long) size * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
                    nativeFunctions().path().pathSamplesCopy(samples, 0, size, output);
                    return NativeGeometry.readVec3List(output, size);
                } finally {
                    nativeFunctions().path().pathSamplesDestroy(samples);
                }
            }
        });
    }
    /** Copies every Path field, including shared snapshots and full provenance.
     * The immutable value survives this handle's destruction.
     * @return complete independent value */
    public PathData data() {
        return withBorrowedHandle(path -> NativePathData.capture(nativeFunctions(), path));
    }

    /**
     * Infrastructure constructor used by navigation providers.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public NavigationPath(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /** Infrastructure bridge for a callback-scoped complete result transfer.
     * @param runtime callback runtime
     * @param request borrowed native request
     * @hidden */
    public void writeHostResult(NativeFunctions runtime, MemorySegment request) {
        if (runtime != nativeFunctions()) throw new IllegalArgumentException("path belongs to another native runtime");
        withBorrowedHandle(value -> {
            runtime.path().pathWriteResult(value, request);
            return null;
        });
    }

    /**
     * Returns the number of spatial samples in this path without materializing them.
     *
     * @return nonnegative point count represented as a Java {@code long} to preserve ABI width
     * @throws IllegalStateException if this path is closed
     * @throws NativeException if native metadata cannot be read
     */
    public long pointCount() {
        try (Arena arena = Arena.ofConfined()) {
            return nativeFunctions().path().pathCount(handle(), arena);
        }
    }

    /**
     * Returns the number of selected topology snapshots, independent of debug rendering settings.
     * @return zero when this provider supplied no topology evidence
     */
    public long corridorCount() {
        try (Arena arena = Arena.ofConfined()) {
            return nativeFunctions().path().pathCorridorCount(handle(), arena);
        }
    }

    /**
     * Retains the exact selected topology of one path span without copying native geometry.
     * @param index zero-based topology span index
     * @return independently owned capture; close it when no longer needed
     */
    public NavigationCorridor corridor(long index) {
        if (index < 0) {
            throw new IndexOutOfBoundsException("corridor index cannot be negative");
        }
        try (Arena arena = Arena.ofConfined()) {
            return new NavigationCorridor(
                    nativeFunctions(), nativeFunctions().path().pathCaptureCorridor(handle(), index, arena));
        }
    }

    /**
     * Copies one path sample into an immutable Java value.
     *
     * @param index zero-based point index
     * @return position, directions and local motion metadata for that sample
     * @throws IndexOutOfBoundsException if {@code index} is negative
     * @throws NativeException if {@code index} is beyond the native point count
     * @throws IllegalStateException if this path is closed
     */
    public PathPoint point(long index) {
        if (index < 0) {
            throw new IndexOutOfBoundsException("index cannot be negative");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment point = NativeStructures.structure(arena, NativeAbi.Size.PATH_POINT_INFO);
            nativeFunctions().path().pathPoint(handle(), index, point);
            return new PathPoint(
                    NativeGeometry.readVec3(point, NativeAbi.PathPointInfo.POINT + NativeAbi.PathPoint.POSITION),
                    NativeGeometry.readVec3(point, NativeAbi.PathPointInfo.POINT + NativeAbi.PathPoint.DIRECTION),
                    NativeGeometry.readVec3(
                            point, NativeAbi.PathPointInfo.POINT + NativeAbi.PathPoint.FACING_DIRECTION),
                    point.get(JAVA_FLOAT, NativeAbi.PathPointInfo.POINT + NativeAbi.PathPoint.CLEARANCE),
                    point.get(JAVA_FLOAT, NativeAbi.PathPointInfo.POINT + NativeAbi.PathPoint.RECOMMENDED_SPEED));
        }
    }

    /**
     * Materializes every native point as an immutable Java list.
     *
     * <p>The returned list and records remain valid after this path is closed. Very large native
     * paths that cannot be indexed by a Java {@link List} are rejected.</p>
     *
     * @return immutable ordered path samples
     * @throws IllegalStateException if this path is closed or exceeds Java list capacity
     * @throws NativeException if a point cannot be copied
     */
    public List<PathPoint> points() {
        long count = pointCount();
        if (count > Integer.MAX_VALUE) {
            throw new IllegalStateException("path is too large for a Java List");
        }
        List<PathPoint> result = new ArrayList<>((int) count);
        for (long index = 0; index < count; index++) {
            result.add(point(index));
        }
        return List.copyOf(result);
    }

    /**
     * Reads aggregate cost, length, clearance and search-work diagnostics.
     *
     * @return immutable path information
     * @throws IllegalStateException if this path is closed
     * @throws NativeException if native metadata cannot be read
     */
    public PathInfo info() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.PATH_INFO);
            nativeFunctions().path().pathInfo(handle(), info);
            return new PathInfo(
                    info.get(JAVA_LONG, NativeAbi.PathInfo.POINT_COUNT),
                    info.get(JAVA_FLOAT, NativeAbi.PathInfo.COST),
                    info.get(JAVA_FLOAT, NativeAbi.PathInfo.LENGTH),
                    info.get(JAVA_FLOAT, NativeAbi.PathInfo.MINIMUM_CLEARANCE),
                    info.get(JAVA_LONG, NativeAbi.PathInfo.EXPANDED_NODES),
                    info.get(JAVA_LONG, NativeAbi.PathInfo.LINE_OF_SIGHT_CHECKS));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().path().pathDestroy(current);
    }
}
