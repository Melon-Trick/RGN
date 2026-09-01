package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;

/**
 * Immutable query view captured from a {@link NavigationWorld}.
 *
 * <p>A snapshot gives synchronous and asynchronous queries a consistent set of volumes while the
 * mutable world streams or reconstructs newer data. Multiple threads may submit/read against the
 * same open snapshot. The application must still ensure that {@link #close()} does not race an
 * active read or a scheduler job that retains it.</p>
 */
public final class NavigationSnapshot extends NativeResource {
    @SuppressWarnings("unused")
    private List<NavigationVolume> retainedVolumes;

    NavigationSnapshot(NativeFunctions nativeFunctions, MemorySegment handle, List<NavigationVolume> retainedVolumes) {
        super(nativeFunctions, handle);
        this.retainedVolumes = retainedVolumes;
    }

    /**
     * Reads snapshot generation and published-volume count.
     *
     * <p>The generation is monotonic within its native world and is useful for diagnostics, cache
     * keys and stale-result policies. It is not guaranteed to be globally unique.</p>
     *
     * @return immutable snapshot metadata
     * @throws IllegalStateException if this snapshot is closed
     * @throws NativeException if metadata cannot be read
     */
    public SnapshotInfo info() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeMemory.structure(arena, NativeMemory.SNAPSHOT_INFO_SIZE);
            nativeFunctions().snapshotInfo(handle(), info);
            return new SnapshotInfo(
                    info.get(JAVA_LONG, NativeAbi.SnapshotInfo.GENERATION),
                    info.get(JAVA_LONG, NativeAbi.SnapshotInfo.VOLUME_COUNT));
        }
    }

    /**
     * Performs a synchronous cross-volume search against this immutable view.
     *
     * @param query start, goal and traversal constraints
     * @return an independently owned path
     * @throws NullPointerException if {@code query} is null
     * @throws IllegalStateException if this snapshot is closed
     * @throws NativeException when no path exists or the search fails
     */
    public NavigationPath findPath(PathQuery query) {
        Objects.requireNonNull(query, "query");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeQuery = NativeMemory.structure(arena, NativeMemory.PATH_QUERY_SIZE);
            NativeMemory.writePathQuery(nativeQuery, 0, query);
            return new NavigationPath(
                    nativeFunctions(), nativeFunctions().snapshotFindPath(handle(), nativeQuery, arena));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().snapshotDestroy(current);
    }

    @Override
    protected void afterClose() {
        retainedVolumes = List.of();
    }
}
