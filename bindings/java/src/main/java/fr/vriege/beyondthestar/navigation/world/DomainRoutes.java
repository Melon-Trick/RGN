package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeIncremental;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Native retained goal routing through fine providers. Attached agents retain the native context
 * after this handle closes. Calls sharing a context are serialized. Goal/profile/revision changes
 * invalidate cached costs; final physical paths are materialized by their terrain providers. */
@SuppressWarnings("exports")
public final class DomainRoutes extends NativeResource {
    private DomainRoutes(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Infrastructure factory.
     * @param runtime runtime
     * @param config native limits and algorithm
     * @param flow repair the whole goal field
     * @return owned context
     * @hidden */
    public static DomainRoutes create(NativeFunctions runtime, IncrementalConfig config, boolean flow) {
        try (var arena = Arena.ofConfined()) {
            var out = arena.allocate(ADDRESS);
            runtime.domainRoutesCreate(NativeIncremental.settings(arena, config), flow ? 1 : 0, out);
            return new DomainRoutes(runtime, out.get(ADDRESS, 0));
        }
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().domainRoutesDestroy(value);
    }

    /** Discards cached fine costs and retained search state. Attached agents keep this context. */
    public void clear() {
        nativeFunctions().domainRoutesClear(handle());
    }

    /** Returns the last coarse repair counters. Node IDs are internal landing states.
     * @return repair information */
    public IncrementalInfo info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeMemory.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().domainRoutesInfo(handle(), data);
            return NativeIncremental.info(data);
        }
    }
}
