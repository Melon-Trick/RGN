package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.ground.NativeGroundDebug;
import fr.vriege.beyondthestar.internal.ground.NativeGroundInfo;
import fr.vriege.beyondthestar.internal.inspection.NativeInspection;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.navigation.inspection.InspectableNavigation;
import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.inspection.NavigationInspection;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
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
public final class GroundNavigation extends NativeResource implements InspectableNavigation, QueryableNavigation {
    /** Retains this immutable mesh for generic provider services, including path batches.
     * @return independently owned provider */
    public NavigationProvider captureProvider() {
        return withBorrowedHandle(source -> NativeHandles.create(
                arena -> nativeFunctions().ground().groundCaptureProvider(source, arena),
                value -> new NavigationProvider(nativeFunctions(), value),
                nativeFunctions().provider()::providerDestroy));
    }

    @Override
    public NavigationInspection inspect(InspectionConfig config) {
        return NativeInspection.capture(
                nativeFunctions(),
                Objects.requireNonNull(config, "config"),
                (request, arena) -> nativeFunctions().inspection().groundInspect(handle(), request, arena));
    }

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
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.GROUND_INFO);
            nativeFunctions().ground().groundInfo(handle(), info);
            return NativeGroundInfo.read(info);
        }
    }

    /**
     * Finds a walkable route between projected ground positions.
     *
     * @param query endpoints, clearance and path-smoothing policy
     * @return an owned native path that the caller must close
     */
    @Override
    public NavigationPath findPath(PathQuery query) {
        return NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().ground().groundFindPath(handle(), request, arena));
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
            MemorySegment snapshot = nativeFunctions().ground().groundCaptureDebug(handle(), arena);
            try {
                return NativeGroundDebug.read(nativeFunctions(), snapshot, arena);
            } finally {
                nativeFunctions().ground().groundDebugDestroy(snapshot);
            }
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().ground().groundDestroy(current);
    }
}
