package fr.vriege.beyondthestar.navigation.ground;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeGroundDebug;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.runtime.NativeResource;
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
@SuppressWarnings("exports")
public final class GroundNavigation extends NativeResource {
    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public GroundNavigation(NativeFunctions nativeFunctions, MemorySegment handle) {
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
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.GENERATED_LINK_COUNT),
                    new GroundBuildTimings(
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.GEOMETRY_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.RASTERIZATION_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.REGIONS_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.CONTOURS_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_MESH_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.DETAIL_MESH_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.LINKS_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.NAVIGATION_DATA_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.TOTAL_NANOSECONDS)));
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

    /**
     * Captures a bounded immutable rendering view of the mesh and its last completed query.
     *
     * <p>The native snapshot is copied before this method returns, so the result remains valid after
     * this navigation object is closed or another query runs.</p>
     *
     * @return tiles, convex polygons, off-mesh links and last-query annotations
     */
    public GroundDebugSnapshot debugSnapshot() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment snapshot = nativeFunctions().groundCaptureDebug(handle(), arena);
            try {
                return NativeGroundDebug.read(nativeFunctions(), snapshot, arena);
            } finally {
                nativeFunctions().groundDebugDestroy(snapshot);
            }
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().groundDestroy(current);
    }
}
