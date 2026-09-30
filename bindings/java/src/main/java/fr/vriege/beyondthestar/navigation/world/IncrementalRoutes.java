package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.planning.incremental.NativeIncremental;
import fr.vriege.beyondthestar.internal.query.topology.NativeTopology;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** Native reverse LPA* and shared flow fields. Retains its source graph after the Java graph closes.
 * Refresh after mutations. Budget refusal retains repair work for a subsequent call.
 * Routes and fields are coarse; resolve portals through domain queries for physical navigation. */
@SuppressWarnings("exports")
public final class IncrementalRoutes extends NativeResource {
    /**
     * Owns a native reverse LPA* service.
     *
     * @param runtime runtime
     *
     * @param handle native owned handle
     *
     * @hidden
     */
    public IncrementalRoutes(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().incremental().incrementalDestroy(current);
    }
    /**
     * Captures the current graph generation for the requested destination.
     *
     * @param goal destination ID
     *
     * @return snapshot admission result
     */
    public IncrementalInfo refresh(long goal) {
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().incremental().incrementalRefresh(handle(), goal, info);
            return NativeIncremental.info(info);
        }
    }
    /**
     * Repairs retained costs and extracts a coarse route for this start.
     *
     * @param start source ID
     *
     * @return bounded repair and route result
     */
    public IncrementalResult find(long start) {
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            var out = arena.allocate(ADDRESS);
            nativeFunctions().incremental().incrementalFind(handle(), start, out, info);
            var route = out.get(ADDRESS, 0);
            var result = route.address() == 0
                    ? Optional.<CoarseRoute>empty()
                    : Optional.of(NativeTopology.route(nativeFunctions(), unused -> route));
            return new IncrementalResult(NativeIncremental.info(info), result);
        }
    }
    /**
     * Returns diagnostics after the native query completes.
     *
     * @return current metadata, with stale status if the graph has changed
     */
    public IncrementalInfo info() {
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().incremental().incrementalInfo(handle(), info);
            return NativeIncremental.info(info);
        }
    }
    /**
     * Repairs costs for all captured nodes and copies the shared-destination field.
     *
     * @return complete captured field; no entries on budget/stale refusal
     */
    public FlowField flowField() {
        try (var arena = Arena.ofConfined()) {
            var out = arena.allocate(ADDRESS);
            nativeFunctions().incremental().incrementalFlow(handle(), out);
            var field = out.get(ADDRESS, 0);
            return NativeIncremental.flow(nativeFunctions(), field, arena);
        }
    }
}
