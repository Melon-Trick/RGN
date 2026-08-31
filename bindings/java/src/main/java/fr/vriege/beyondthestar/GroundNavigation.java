package fr.vriege.beyondthestar;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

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

    /**
     * Returns immutable build statistics and represented bounds.
     *
     * @return the current immutable mesh summary
     */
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
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_COUNT),
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.GENERATED_LINK_COUNT));
        }
    }

    /**
     * Finds a walkable route between projected ground positions.
     *
     * @param query endpoints, clearance and path-smoothing policy
     * @return an owned native path that the caller must close
     */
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
