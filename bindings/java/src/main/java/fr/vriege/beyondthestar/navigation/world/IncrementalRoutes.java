package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeTopology;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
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
        nativeFunctions().incrementalDestroy(current);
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
            var info = NativeMemory.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().incrementalRefresh(handle(), goal, info);
            return readInfo(info);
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
            var info = NativeMemory.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            var out = arena.allocate(ADDRESS);
            nativeFunctions().incrementalFind(handle(), start, out, info);
            var route = out.get(ADDRESS, 0);
            var result = route.address() == 0
                    ? Optional.<CoarseRoute>empty()
                    : Optional.of(NativeTopology.route(nativeFunctions(), unused -> route));
            return new IncrementalResult(readInfo(info), result);
        }
    }
    /**
     * Returns diagnostics after the native query completes.
     *
     * @return current metadata, with stale status if the graph has changed
     */
    public IncrementalInfo info() {
        try (var arena = Arena.ofConfined()) {
            var info = NativeMemory.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().incrementalInfo(handle(), info);
            return readInfo(info);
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
            nativeFunctions().incrementalFlow(handle(), out);
            var field = out.get(ADDRESS, 0);
            try {
                var data = NativeMemory.structure(arena, NativeAbi.IncrementalInfo.SIZE);
                nativeFunctions().flowInfo(field, data);
                var info = readInfo(data);
                long count = info.status() == PathResultStatus.SUCCESS ? info.nodeCount() : 0;
                var buffer = arena.allocate(Math.multiplyExact(count, NativeAbi.FlowEntry.SIZE), 8);
                nativeFunctions().flowCopyEntries(field, 0, count, buffer);
                var entries = new ArrayList<FlowEntry>(Math.toIntExact(count));
                for (long i = 0; i < count; i++) {
                    var row = buffer.asSlice(i * NativeAbi.FlowEntry.SIZE, NativeAbi.FlowEntry.SIZE);
                    entries.add(new FlowEntry(
                            row.get(JAVA_LONG, NativeAbi.FlowEntry.NODE),
                            row.get(JAVA_LONG, NativeAbi.FlowEntry.NEXT),
                            row.get(JAVA_DOUBLE, NativeAbi.FlowEntry.COST),
                            NativeMemory.readVec3(row, NativeAbi.FlowEntry.DIRECTION),
                            row.get(JAVA_INT, NativeAbi.FlowEntry.REACHABLE) != 0,
                            row.get(JAVA_LONG, NativeAbi.FlowEntry.PORTAL_INDEX)));
                }
                return new FlowField(info, entries);
            } finally {
                nativeFunctions().flowDestroy(field);
            }
        }
    }

    private static IncrementalInfo readInfo(MemorySegment data) {
        return new IncrementalInfo(
                PathResultStatus.values()[data.get(JAVA_INT, NativeAbi.IncrementalInfo.STATUS)],
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.GENERATION),
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.GOAL),
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.NODE_COUNT),
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.PORTAL_COUNT),
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.EXPANDED_NODES),
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.REUSED_NODES),
                data.get(JAVA_LONG, NativeAbi.IncrementalInfo.QUEUED_NODES));
    }
}
