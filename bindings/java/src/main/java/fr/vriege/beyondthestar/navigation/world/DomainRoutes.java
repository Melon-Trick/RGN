package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.planning.incremental.NativeIncremental;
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
            NativeIncremental.settings(runtime, arena, config, settings -> {
                runtime.incremental().domainRoutesCreate(settings, flow ? 1 : 0, out);
                return null;
            });
            return new DomainRoutes(runtime, out.get(ADDRESS, 0));
        }
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().incremental().domainRoutesDestroy(value);
    }

    /** Discards cached fine costs and retained search state. Attached agents keep this context. */
    public void clear() {
        nativeFunctions().incremental().domainRoutesClear(handle());
    }

    /** Returns the last repair within a terrain provider.
     * @param provider low-level provider ID, or zero for aggregate counters without goal/generation
     * @return internal graph diagnostics, invalid request if not captured */
    public IncrementalInfo providerInfo(long provider) {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().incremental().domainRoutesProviderInfo(handle(), provider, data);
            return NativeIncremental.info(data);
        }
    }

    /** Returns the last coarse repair counters. Node IDs are internal landing states.
     * @return repair information */
    public IncrementalInfo info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
            nativeFunctions().incremental().domainRoutesInfo(handle(), data);
            return NativeIncremental.info(data);
        }
    }
}
