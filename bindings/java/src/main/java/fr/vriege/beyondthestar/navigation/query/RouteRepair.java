package fr.vriege.beyondthestar.navigation.query;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** Owned native repair result. Inspect failures without losing work/reuse diagnostics. */
@SuppressWarnings("exports")
public final class RouteRepair extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned repair
     * @hidden */
    public RouteRepair(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Exact native repair diagnostics.
     * @param level escalation
     * @param status search result
     * @param rejoinPointIndex reused suffix start
     * @param validatedSegments tested segments, including connection to the current point
     * @param repairCandidatesEvaluated attempted rejoin candidates
     * @param reusedPathPoints retained suffix points
     * @param searchedNodes expanded search nodes
     * @param hasPath whether the result retains any path data */
    public record Info(
            ReplanLevel level,
            PathResultStatus status,
            long rejoinPointIndex,
            long validatedSegments,
            long repairCandidatesEvaluated,
            long reusedPathPoints,
            long searchedNodes,
            boolean hasPath) {}
    /** Reads counters and outcome.
     * @return immutable diagnostics */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.ReplanInfo.SIZE);
            nativeFunctions().provider().replanInfo(handle(), out);
            return new Info(
                    ReplanLevel.values()[out.get(JAVA_INT, NativeAbi.ReplanInfo.LEVEL)],
                    PathResultStatus.values()[out.get(JAVA_INT, NativeAbi.ReplanInfo.STATUS)],
                    out.get(JAVA_LONG, NativeAbi.ReplanInfo.REJOIN_POINT_INDEX),
                    out.get(JAVA_LONG, NativeAbi.ReplanInfo.VALIDATED_SEGMENTS),
                    out.get(JAVA_LONG, NativeAbi.ReplanInfo.REPAIR_CANDIDATES_EVALUATED),
                    out.get(JAVA_LONG, NativeAbi.ReplanInfo.REUSED_PATH_POINTS),
                    out.get(JAVA_LONG, NativeAbi.ReplanInfo.SEARCHED_NODES),
                    out.get(JAVA_INT, NativeAbi.ReplanInfo.HAS_PATH) != 0);
        }
    }
    /** Reads the native diagnostic.
     * @return text */
    public String message() {
        return NativeHandles.name(handle(), nativeFunctions().provider()::replanMessage);
    }
    /** Copies the retained route independently of this result.
     * @return optional owned path, to close explicitly */
    public Optional<NavigationPath> path() {
        return withBorrowedHandle(owner -> {
            if (!info().hasPath()) return Optional.empty();
            return Optional.of(NativeHandles.create(
                    arena -> nativeFunctions().provider().replanPath(owner, arena),
                    value -> new NavigationPath(nativeFunctions(), value),
                    nativeFunctions().path()::pathDestroy));
        });
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().provider().replanDestroy(value);
    }
}
