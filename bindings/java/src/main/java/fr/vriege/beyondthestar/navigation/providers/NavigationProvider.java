package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeQueries;
import fr.vriege.beyondthestar.internal.NativeVolumeView;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Function;

/** Retained native provider, queryable directly or registered in an Engine. */
@SuppressWarnings("exports")
public final class NavigationProvider extends NativeResource implements QueryableNavigation {
    /** Infrastructure constructor.
     * @param functions native runtime
     * @param handle owned provider
     * @hidden */
    public NavigationProvider(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /** Reads immutable voxels during a confined callback. The view must not escape the callback.
     * Non-volume providers explicitly return NOT_SUPPORTED through NativeException.
     * @param reader synchronous reader
     * @param <T> result type
     * @return reader result */
    public <T> T readVolume(Function<VolumeQueryView, T> reader) {
        Objects.requireNonNull(reader, "reader");
        return withBorrowedHandle(owner -> {
            try (Arena arena = Arena.ofConfined()) {
                var data = NativeMemory.structure(arena, NativeAbi.PluginVolumeView.SIZE);
                nativeFunctions().providerVolumeView(owner, data);
                var thread = Thread.currentThread();
                Runnable guard = () -> {
                    if (!arena.scope().isAlive() || Thread.currentThread() != thread)
                        throw new IllegalStateException("volume view is outside its reader scope");
                };
                return reader.apply(NativeVolumeView.optional(data, guard).orElseThrow());
            }
        });
    }

    @Override
    public NavigationPath findPath(PathQuery query) {
        Objects.requireNonNull(query, "query");
        return withBorrowedHandle(owner -> NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().providerFindPath(owner, request, arena)));
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().providerDestroy(handle);
    }
}
