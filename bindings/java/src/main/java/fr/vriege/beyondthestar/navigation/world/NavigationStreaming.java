package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeChunkLoader;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeHandles;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeTopology;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Native invoker-driven Volume streaming. Serialize host operations; callbacks must not mutate
 * this system. Captured snapshots remain usable after unload/close. Individual load failures are
 * exposed by stats/events; Java callback exceptions are rethrown after native accounting. */
@SuppressWarnings("exports")
public final class NavigationStreaming extends NativeResource {
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param handle owned system
     * @hidden */
    public NavigationStreaming(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Registers a retained loader.
     * @param id nonzero chunk identity
     * @param bounds advertised bounds
     * @param estimatedBytes residency estimate
     * @param loader host callback */
    public void register(long id, Bounds3 bounds, long estimatedBytes, ChunkLoader loader) {
        if (id == 0 || estimatedBytes < 0) throw new IllegalArgumentException("invalid chunk registration");
        withBorrowedHandle(stream -> {
            NativeChunkLoader.register(nativeFunctions(), stream, id, bounds, estimatedBytes, loader);
            return null;
        });
    }
    /** Removes a registration and its resident payload.
     * @param id registered chunk */
    public void unregister(long id) {
        nativeFunctions().streamingUnregisterChunk(handle(), id);
    }
    /** Adds a moving residency source.
     * @param position observed position
     * @param loadRadius load distance
     * @param unloadRadius unload distance, at least loadRadius
     * @return native identity */
    public long addInvoker(Vec3 position, float loadRadius, float unloadRadius) {
        try (var arena = Arena.ofConfined()) {
            return nativeFunctions()
                    .streamingAddInvoker(handle(), invoker(arena, 0, position, loadRadius, unloadRadius), arena);
        }
    }
    /** Moves or configures a residency source.
     * @param id native identity
     * @param position observed position
     * @param loadRadius load distance
     * @param unloadRadius unload distance */
    public void updateInvoker(long id, Vec3 position, float loadRadius, float unloadRadius) {
        try (var arena = Arena.ofConfined()) {
            nativeFunctions().streamingUpdateInvoker(handle(), invoker(arena, id, position, loadRadius, unloadRadius));
        }
    }
    /** Removes a residency source.
     * @param id native identity */
    public void removeInvoker(long id) {
        nativeFunctions().streamingRemoveInvoker(handle(), id);
    }
    /** Advances native loads/unloads and publication. Does not imply every requested load succeeded. */
    public void update() {
        withBorrowedHandle(stream -> {
            nativeFunctions().streamingUpdate(stream);
            return null;
        });
    }
    /** Clears registrations, invokers and resident data; cumulative native counters are preserved. */
    public void clear() {
        nativeFunctions().streamingClear(handle());
    }
    /** Reads native residency diagnostics.
     * @return copied counters */
    public StreamingStats stats() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeMemory.structure(arena, NativeAbi.StreamingStats.SIZE);
            nativeFunctions().streamingGetStats(handle(), data);
            return new StreamingStats(
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.REGISTERED_CHUNKS),
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.LOADED_CHUNKS),
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.LOADED_VOLUMES),
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.ESTIMATED_LOADED_BYTES),
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.LOAD_COUNT),
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.UNLOAD_COUNT),
                    data.get(JAVA_LONG, NativeAbi.StreamingStats.FAILED_LOAD_COUNT));
        }
    }
    /** Copies sorted resident chunk identities.
     * @return independent IDs */
    public long[] loadedChunks() {
        try (var arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            nativeFunctions().streamingLoadedChunks(handle(), MemorySegment.NULL, 0, count);
            long size = count.get(JAVA_LONG, 0);
            var ids = arena.allocate(Math.multiplyExact(size, 8), 8);
            nativeFunctions().streamingLoadedChunks(handle(), ids, size, count);
            return ids.toArray(JAVA_LONG);
        }
    }
    /** Captures the current native world for direct or queued queries.
     * @return independently owned immutable snapshot */
    public NavigationSnapshot captureSnapshot() {
        return NativeHandles.create(
                arena -> nativeFunctions().streamingCaptureSnapshot(handle(), arena),
                value -> new NavigationSnapshot(nativeFunctions(), value, List.of()),
                nativeFunctions()::snapshotDestroy);
    }

    private static MemorySegment invoker(Arena arena, long id, Vec3 position, float load, float unload) {
        var result = arena.allocate(NativeAbi.StreamingInvoker.SIZE, 8);
        result.set(JAVA_LONG, NativeAbi.StreamingInvoker.ID, id);
        NativeMemory.writeVec3(result, NativeAbi.StreamingInvoker.POSITION, position);
        result.set(JAVA_FLOAT, NativeAbi.StreamingInvoker.LOAD_RADIUS, load);
        result.set(JAVA_FLOAT, NativeAbi.StreamingInvoker.UNLOAD_RADIUS, unload);
        return result;
    }

    /** Routes through registered bounds, without invoking loaders or validating a fine path.
     * @param start source position
     * @param goal destination position
     * @return independent coarse route */
    public CoarseRoute route(Vec3 start, Vec3 goal) {
        return NativeTopology.route(
                nativeFunctions(),
                arena -> nativeFunctions()
                        .streamingRoute(
                                handle(),
                                NativeTopology.point(arena, start),
                                NativeTopology.point(arena, goal),
                                arena));
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().streamingDestroy(current);
    }
}
