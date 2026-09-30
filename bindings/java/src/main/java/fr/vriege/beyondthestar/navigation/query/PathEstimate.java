package fr.vriege.beyondthestar.navigation.query;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** Owned native estimate, including an optional already materialized route. */
@SuppressWarnings("exports")
public final class PathEstimate extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned estimate
     * @hidden */
    public PathEstimate(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Complete estimate metadata.
     * @param status exact search result
     * @param cost search cost
     * @param endpoint actual reachable endpoint
     * @param endpointProjectionTolerance uncertainty of projection in world units
     * @param hasPath whether a complete native path was retained */
    public record Info(
            PathResultStatus status, float cost, Vec3 endpoint, float endpointProjectionTolerance, boolean hasPath) {}

    /** Reads metadata without issuing another search.
     * @return metadata */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.EstimateInfo.SIZE);
            nativeFunctions().provider().estimateInfo(handle(), out);
            return new Info(
                    PathResultStatus.values()[out.get(JAVA_INT, NativeAbi.EstimateInfo.STATUS)],
                    out.get(JAVA_FLOAT, NativeAbi.EstimateInfo.COST),
                    NativeGeometry.readVec3(out, NativeAbi.EstimateInfo.ENDPOINT),
                    out.get(JAVA_FLOAT, NativeAbi.EstimateInfo.ENDPOINT_PROJECTION_TOLERANCE),
                    out.get(JAVA_INT, NativeAbi.EstimateInfo.HAS_PATH) != 0);
        }
    }
    /** Copies the diagnostic text.
     * @return native diagnostic */
    public String message() {
        return NativeHandles.name(handle(), nativeFunctions().provider()::estimateMessage);
    }

    /** Copies a retained path independently; never searches again.
     * @return optional owned path, to close separately */
    public Optional<NavigationPath> path() {
        return withBorrowedHandle(owner -> {
            if (!info().hasPath()) return Optional.empty();
            return Optional.of(NativeHandles.create(
                    arena -> nativeFunctions().provider().estimatePath(owner, arena),
                    value -> new NavigationPath(nativeFunctions(), value),
                    nativeFunctions().path()::pathDestroy));
        });
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().provider().estimateDestroy(value);
    }
}
