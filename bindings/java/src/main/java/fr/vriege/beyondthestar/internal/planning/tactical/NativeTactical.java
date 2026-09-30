package fr.vriege.beyondthestar.internal.planning.tactical;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.tactical.TacticalConfig;
import fr.vriege.beyondthestar.navigation.tactical.TacticalQuery;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Shared tactical transport; all construction and scoring run in native code. */
public final class NativeTactical {
    private NativeTactical() {}

    public static MemorySegment settings(Arena arena, TacticalConfig config) {
        var out = NativeStructures.structure(arena, NativeAbi.TacticalSettings.SIZE);
        out.set(JAVA_LONG, NativeAbi.TacticalSettings.MAXIMUM_ENUMERATED_VOXELS, config.maximumEnumeratedVoxels());
        out.set(JAVA_LONG, NativeAbi.TacticalSettings.MAXIMUM_REGIONS, config.maximumRegions());
        out.set(JAVA_LONG, NativeAbi.TacticalSettings.MAXIMUM_VISIBILITY_PAIRS, config.maximumVisibilityPairs());
        out.set(JAVA_INT, NativeAbi.TacticalSettings.BUILD_VISIBILITY, config.buildVisibility() ? 1 : 0);
        return out;
    }

    public static MemorySegment query(Arena arena, TacticalQuery query) {
        var out = NativeStructures.structure(arena, NativeAbi.TacticalQuery.SIZE);
        NativeGeometry.writeVec3(out, NativeAbi.TacticalQuery.ORIGIN, query.origin());
        out.set(JAVA_INT, NativeAbi.TacticalQuery.VISIBILITY, query.visibility().ordinal());
        out.set(ADDRESS, NativeAbi.TacticalQuery.OBSERVERS, NativeGeometry.writeVec3List(arena, query.observers()));
        out.set(
                JAVA_LONG,
                NativeAbi.TacticalQuery.OBSERVER_COUNT,
                query.observers().size());
        out.set(JAVA_FLOAT, NativeAbi.TacticalQuery.DISTANCE_WEIGHT, query.distanceWeight());
        out.set(JAVA_FLOAT, NativeAbi.TacticalQuery.VISIBILITY_WEIGHT, query.visibilityWeight());
        out.set(JAVA_FLOAT, NativeAbi.TacticalQuery.SPACE_WEIGHT, query.spaceWeight());
        out.set(JAVA_LONG, NativeAbi.TacticalQuery.MAXIMUM_RESULTS, query.maximumResults());
        return out;
    }
}
