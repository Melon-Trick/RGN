package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.IncrementalConfig;
import fr.vriege.beyondthestar.navigation.world.IncrementalInfo;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared marshalling for coarse and provider-backed incremental routing. */
public final class NativeIncremental {
    private NativeIncremental() {}

    public static MemorySegment settings(Arena arena, IncrementalConfig config) {
        var settings = NativeMemory.structure(arena, NativeAbi.IncrementalSettings.SIZE);
        settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_NODES, config.maximumNodes());
        settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_PORTALS, config.maximumPortals());
        settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
        settings.set(
                JAVA_INT,
                NativeAbi.IncrementalSettings.ALGORITHM,
                config.algorithm().ordinal());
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
}
