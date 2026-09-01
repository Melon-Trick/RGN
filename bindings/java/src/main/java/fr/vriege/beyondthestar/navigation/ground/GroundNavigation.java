package fr.vriege.beyondthestar.navigation.ground;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;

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
                return readDebugSnapshot(snapshot, arena);
            } finally {
                nativeFunctions().groundDebugDestroy(snapshot);
            }
        }
    }

    private GroundDebugSnapshot readDebugSnapshot(MemorySegment snapshot, Arena arena) {
        MemorySegment info = NativeMemory.structure(arena, NativeMemory.GROUND_DEBUG_INFO_SIZE);
        nativeFunctions().groundDebugInfo(snapshot, info);
        int tileCount = collectionSize(info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.TILE_COUNT), "tile");
        int polygonCount = collectionSize(info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.POLYGON_COUNT), "polygon");
        int linkCount = collectionSize(info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.LINK_COUNT), "link");

        List<GroundDebugTile> tiles = new ArrayList<>(tileCount);
        MemorySegment tile = NativeMemory.structure(arena, NativeMemory.GROUND_DEBUG_TILE_SIZE);
        for (int index = 0; index < tileCount; index++) {
            nativeFunctions().groundDebugTile(snapshot, index, tile);
            tiles.add(new GroundDebugTile(
                    NativeMemory.readBounds(tile, NativeAbi.GroundDebugTile.BOUNDS),
                    tile.get(JAVA_INT, NativeAbi.GroundDebugTile.GRID_X),
                    tile.get(JAVA_INT, NativeAbi.GroundDebugTile.GRID_Y),
                    tile.get(JAVA_INT, NativeAbi.GroundDebugTile.LAYER),
                    tile.get(JAVA_LONG, NativeAbi.GroundDebugTile.FIRST_POLYGON),
                    tile.get(JAVA_LONG, NativeAbi.GroundDebugTile.POLYGON_COUNT)));
        }

        List<GroundDebugPolygon> polygons = new ArrayList<>(polygonCount);
        MemorySegment polygon = NativeMemory.structure(arena, NativeMemory.GROUND_DEBUG_POLYGON_SIZE);
        for (int index = 0; index < polygonCount; index++) {
            nativeFunctions().groundDebugPolygon(snapshot, index, polygon);
            int vertexCount = polygon.get(JAVA_INT, NativeAbi.GroundDebugPolygon.VERTEX_COUNT);
            List<Vec3> vertices = new ArrayList<>(vertexCount);
            for (int vertex = 0; vertex < vertexCount; vertex++) {
                vertices.add(NativeMemory.readVec3(
                        polygon, NativeAbi.GroundDebugPolygon.VERTICES + (long) vertex * NativeAbi.Size.VEC3));
            }
            int flags = polygon.get(JAVA_INT, NativeAbi.GroundDebugPolygon.FLAGS);
            polygons.add(new GroundDebugPolygon(
                    vertices,
                    polygon.get(JAVA_LONG, NativeAbi.GroundDebugPolygon.REFERENCE),
                    polygon.get(JAVA_INT, NativeAbi.GroundDebugPolygon.AREA),
                    (flags & 1) != 0,
                    (flags & 2) != 0,
                    (flags & 4) != 0,
                    (flags & 8) != 0,
                    (flags & 16) != 0));
        }

        List<GroundDebugLink> links = new ArrayList<>(linkCount);
        MemorySegment link = NativeMemory.structure(arena, NativeMemory.GROUND_DEBUG_LINK_SIZE);
        for (int index = 0; index < linkCount; index++) {
            nativeFunctions().groundDebugLink(snapshot, index, link);
            int flags = link.get(JAVA_INT, NativeAbi.GroundDebugLink.FLAGS);
            links.add(new GroundDebugLink(
                    NativeMemory.readVec3(link, NativeAbi.GroundDebugLink.START),
                    NativeMemory.readVec3(link, NativeAbi.GroundDebugLink.END),
                    link.get(java.lang.foreign.ValueLayout.JAVA_FLOAT, NativeAbi.GroundDebugLink.RADIUS),
                    Integer.toUnsignedLong(link.get(JAVA_INT, NativeAbi.GroundDebugLink.IDENTIFIER)),
                    (flags & 1) != 0,
                    (flags & 2) != 0,
                    (flags & 16) != 0,
                    (flags & 4) != 0,
                    (flags & 8) != 0));
        }

        return new GroundDebugSnapshot(
                GroundDebugQueryState.fromNative(info.get(JAVA_INT, NativeAbi.GroundDebugInfo.QUERY_STATE)),
                NativeMemory.readVec3(info, NativeAbi.GroundDebugInfo.QUERY_START),
                NativeMemory.readVec3(info, NativeAbi.GroundDebugInfo.QUERY_GOAL),
                optionalVec3(
                        info, NativeAbi.GroundDebugInfo.HAS_PROJECTED_START, NativeAbi.GroundDebugInfo.PROJECTED_START),
                optionalVec3(
                        info, NativeAbi.GroundDebugInfo.HAS_PROJECTED_GOAL, NativeAbi.GroundDebugInfo.PROJECTED_GOAL),
                info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.CORRIDOR_POLYGON_COUNT),
                tiles,
                polygons,
                links);
    }

    private static Optional<Vec3> optionalVec3(MemorySegment info, long presenceOffset, long valueOffset) {
        return info.get(JAVA_INT, presenceOffset) == 0
                ? Optional.empty()
                : Optional.of(NativeMemory.readVec3(info, valueOffset));
    }

    private static int collectionSize(long count, String kind) {
        if (count < 0L || count > Integer.MAX_VALUE) {
            throw new IllegalStateException("native ground debug " + kind + " count is not representable in Java");
        }
        return (int) count;
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().groundDestroy(current);
    }
}
