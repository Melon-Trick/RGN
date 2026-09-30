package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.query.topology.NativeTopology;
import fr.vriege.beyondthestar.internal.world.residency.NativeResidency;
import fr.vriege.beyondthestar.internal.world.streaming.NativeChunkLoader;
import fr.vriege.beyondthestar.internal.world.streaming.NativeInvoker;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.function.Consumer;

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
        nativeFunctions().streaming().streamingUnregisterChunk(handle(), id);
    }
    /** Adds a moving residency source.
     * @param position observed position
     * @param loadRadius load distance
     * @param unloadRadius unload distance, at least loadRadius
     * @return native identity */
    public long addInvoker(Vec3 position, float loadRadius, float unloadRadius) {
        return NativeInvoker.invoke(
                0,
                position,
                loadRadius,
                unloadRadius,
                (data, arena) -> nativeFunctions().streaming().streamingAddInvoker(handle(), data, arena));
    }
    /** Moves or configures a residency source.
     * @param id native identity
     * @param position observed position
     * @param loadRadius load distance
     * @param unloadRadius unload distance */
    public void updateInvoker(long id, Vec3 position, float loadRadius, float unloadRadius) {
        NativeInvoker.invoke(id, position, loadRadius, unloadRadius, (data, arena) -> {
            nativeFunctions().streaming().streamingUpdateInvoker(handle(), data);
            return null;
        });
    }
    /** Removes a residency source.
     * @param id native identity */
    public void removeInvoker(long id) {
        nativeFunctions().streaming().streamingRemoveInvoker(handle(), id);
    }
    /** Advances native loads/unloads and publication. Does not imply every requested load succeeded. */
    public void update() {
        withBorrowedHandle(stream -> {
            nativeFunctions().streaming().streamingUpdate(stream);
            return null;
        });
    }
    /** Clears registrations, invokers and resident data; cumulative native counters are preserved. */
    public void clear() {
        nativeFunctions().streaming().streamingClear(handle());
    }
    /** Reads native residency diagnostics.
     * @return copied counters */
    public StreamingStats stats() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.StreamingStats.SIZE);
            nativeFunctions().streaming().streamingGetStats(handle(), data);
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
            nativeFunctions().streaming().streamingLoadedChunks(handle(), MemorySegment.NULL, 0, count);
            long size = count.get(JAVA_LONG, 0);
            var ids = arena.allocate(Math.multiplyExact(size, 8), 8);
            nativeFunctions().streaming().streamingLoadedChunks(handle(), ids, size, count);
            return ids.toArray(JAVA_LONG);
        }
    }
    /** Captures the current native world for direct or queued queries.
     * @return independently owned immutable snapshot */
    public NavigationSnapshot captureSnapshot() {
        return NativeHandles.create(
                arena -> nativeFunctions().streaming().streamingCaptureSnapshot(handle(), arena),
                value -> new NavigationSnapshot(nativeFunctions(), value, List.of()),
                nativeFunctions().world()::snapshotDestroy);
    }

    /** Routes through registered bounds, without invoking loaders or validating a fine path.
     * @param start source position
     * @param goal destination position
     * @return independent coarse route */
    public CoarseRoute route(Vec3 start, Vec3 goal) {
        return NativeTopology.route(
                nativeFunctions(),
                arena -> nativeFunctions()
                        .streaming()
                        .streamingRoute(
                                handle(),
                                NativeTopology.point(arena, start),
                                NativeTopology.point(arena, goal),
                                arena));
    }

    /** Configures shared residency policy; takes effect on the next update.
     * @param configure fluent options */
    public void residency(Consumer<ResidencySetup> configure) {
        NativeResidency.configure(
                ResidencyConfig.configure(configure),
                data -> nativeFunctions().streaming().streamingResidency(handle(), data));
    }
    /** Sets corridor pinning and host rebuild cost for a registered terrain.
     * @param id terrain identity
     * @param configure fluent hint; defaults release pin and reset cost */
    public void residencyHint(long id, Consumer<ResidencyHintSetup> configure) {
        NativeResidency.hint(
                ResidencyHint.configure(configure),
                data -> nativeFunctions().streaming().streamingResidencyHint(handle(), id, data));
    }
    /** Sets linear prediction velocity; updateInvoker resets it to zero.
     * @param id invoker identity
     * @param velocity world units per second */
    public void invokerVelocity(long id, Vec3 velocity) {
        try (var arena = Arena.ofConfined()) {
            nativeFunctions().streaming().streamingInvokerVelocity(handle(), id, NativeTopology.point(arena, velocity));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().streaming().streamingDestroy(current);
    }
}
