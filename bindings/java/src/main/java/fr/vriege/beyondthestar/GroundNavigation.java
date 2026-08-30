package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/**
 * Immutable, Recast-backed ground navigation mesh built for one agent envelope.
 *
 * <p>Construction rasterizes supplied triangles and publishes the complete mesh transactionally.
 * Path queries project both endpoints onto walkable polygons, search a polygon corridor and return
 * its straight path. Hosts that stream worlds should build a replacement away from latency-sensitive
 * threads, atomically publish it, then close the retired instance after its readers finish.</p>
 */
public final class GroundNavigation extends NativeResource {
    GroundNavigation(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /** Returns immutable build statistics and represented bounds. */
    public GroundNavigationInfo info() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeMemory.structure(arena, NativeMemory.GROUND_INFO_SIZE);
            nativeFunctions().groundInfo(handle(), info);
            return new GroundNavigationInfo(
                NativeMemory.readBounds(info, NativeAbi.GroundInfo.BOUNDS),
                info.get(JAVA_INT, NativeAbi.GroundInfo.WIDTH),
                info.get(JAVA_INT, NativeAbi.GroundInfo.DEPTH),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.TRIANGLE_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.WALKABLE_TRIANGLE_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.SPAN_COUNT),
                info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_COUNT));
        }
    }

    /** Finds a walkable route between projected ground positions. */
    public NavigationPath findPath(PathQuery query) {
        Objects.requireNonNull(query, "query");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeQuery = NativeMemory.structure(arena, NativeMemory.PATH_QUERY_SIZE);
            NativeMemory.writePathQuery(nativeQuery, 0, query);
            return new NavigationPath(
                nativeFunctions(), nativeFunctions().groundFindPath(handle(), nativeQuery, arena));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().groundDestroy(current);
    }
}
