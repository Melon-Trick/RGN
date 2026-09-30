package fr.vriege.beyondthestar.internal.planning.incremental;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.FlowEntry;
import fr.vriege.beyondthestar.navigation.world.FlowField;
import fr.vriege.beyondthestar.navigation.world.IncrementalConfig;
import fr.vriege.beyondthestar.navigation.world.IncrementalInfo;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.function.Function;

/** Shared marshalling for coarse and provider-backed incremental routing. */
public final class NativeIncremental {
    private NativeIncremental() {}

    public static <T> T settings(
            NativeFunctions runtime, Arena arena, IncrementalConfig config, Function<MemorySegment, T> operation) {
        if (config.memoryBudget() == null) return operation.apply(settings(arena, config, MemorySegment.NULL));
        return config.memoryBudget().borrow(runtime, budget -> operation.apply(settings(arena, config, budget)));
    }

    private static MemorySegment settings(Arena arena, IncrementalConfig config, MemorySegment budget) {
        var settings = NativeStructures.structure(arena, NativeAbi.IncrementalSettings.SIZE);
        settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_NODES, config.maximumNodes());
        settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_PORTALS, config.maximumPortals());
        settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
        settings.set(
                JAVA_INT,
                NativeAbi.IncrementalSettings.ALGORITHM,
                config.algorithm().ordinal());
        settings.set(JAVA_INT, NativeAbi.IncrementalSettings.FINE_GRAPH, config.fineGraph() ? 1 : 0);
        settings.set(ADDRESS, NativeAbi.IncrementalSettings.MEMORY_BUDGET, budget);
        settings.set(
                JAVA_INT,
                NativeAbi.IncrementalSettings.COMPUTE_BACKEND,
                config.computeBackend().ordinal());
        return settings;
    }

    public static IncrementalInfo info(MemorySegment data) {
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

    /** Copies and releases an owned native field using the common transport. */
    public static FlowField flow(NativeFunctions functions, MemorySegment field, Arena arena) {
        try {
            var data = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            functions.incremental().flowInfo(field, data);
            var info = NativeIncremental.info(data);
            long count = info.status() == PathResultStatus.SUCCESS ? info.nodeCount() : 0;
            var buffer = arena.allocate(Math.multiplyExact(count, NativeAbi.FlowEntry.SIZE), 8);
            functions.incremental().flowCopyEntries(field, 0, count, buffer);
            var positions = arena.allocate(Math.multiplyExact(count, NativeAbi.Size.VEC3), 4);
            functions.incremental().flowCopyPositions(field, 0, count, positions);
            var entries = new ArrayList<FlowEntry>(Math.toIntExact(count));
            for (long i = 0; i < count; i++) {
                var row = buffer.asSlice(i * NativeAbi.FlowEntry.SIZE, NativeAbi.FlowEntry.SIZE);
                entries.add(new FlowEntry(
                        row.get(JAVA_LONG, NativeAbi.FlowEntry.NODE),
                        row.get(JAVA_LONG, NativeAbi.FlowEntry.NEXT),
                        row.get(JAVA_DOUBLE, NativeAbi.FlowEntry.COST),
                        NativeGeometry.readVec3(row, NativeAbi.FlowEntry.DIRECTION),
                        row.get(JAVA_INT, NativeAbi.FlowEntry.REACHABLE) != 0,
                        row.get(JAVA_LONG, NativeAbi.FlowEntry.PORTAL_INDEX),
                        NativeGeometry.readVec3(positions, i * NativeAbi.Size.VEC3)));
            }
            return new FlowField(info, entries);
        } finally {
            functions.incremental().flowDestroy(field);
        }
    }
}
