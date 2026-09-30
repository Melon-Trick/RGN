package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.archive.NativeArchiveIO;
import fr.vriege.beyondthestar.internal.archive.NativeArchiveMemory;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.io.IOException;
import java.io.OutputStream;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.function.Consumer;

/** Native chunk archive, preparation and ordered edits. Serialize access to shared payloads;
 * returned chunks and volumes alias their native data, even through independent handles. */
@SuppressWarnings("exports")
public final class NavigationWorldArchive extends NativeResource {
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param handle owned archive
     * @hidden */
    public NavigationWorldArchive(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().archive().worldArchiveDestroy(current);
    }
    /** Returns copied counters.
     * @return copied counters */
    public WorldArchiveInfo info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.WorldArchiveInfo.SIZE);
            nativeFunctions().archive().worldArchiveGetInfo(handle(), data);
            return new WorldArchiveInfo(
                    data.get(JAVA_LONG, NativeAbi.WorldArchiveInfo.CHUNK_COUNT),
                    data.get(JAVA_LONG, NativeAbi.WorldArchiveInfo.DELTA_COUNT));
        }
    }
    /** Retains a unique chunk record.
     * @param chunk registration */
    public void addChunk(WorldChunk chunk) {
        try (var arena = Arena.ofConfined()) {
            nativeFunctions()
                    .archive()
                    .worldArchiveAddChunk(
                            handle(), NativeArchiveMemory.records(arena, nativeFunctions(), List.of(chunk)));
        }
    }
    /** Generates boundary connectivity for an empty archive, without changing input chunks.
     * @param chunks complete generation
     * @param configure budgets and worker configuration
     * @return native work counters */
    public ChunkBuildStats prepare(List<WorldChunk> chunks, Consumer<ChunkBuildSetup> configure) {
        return prepare(chunks, ChunkBuildConfig.configure(configure), false);
    }
    /** Incrementally rebuilds existing chunk identities and their affected neighbours.
     * @param replacements changed records
     * @param configure budgets and worker configuration
     * @return native work counters */
    public ChunkBuildStats rebuild(List<WorldChunk> replacements, Consumer<ChunkBuildSetup> configure) {
        return prepare(replacements, ChunkBuildConfig.configure(configure), true);
    }
    /** Native preparation entry with an immutable configuration.
     * @param chunks records
     * @param config preparation policy
     * @param rebuild whether to incrementally replace existing records
     * @return native work counters */
    public ChunkBuildStats prepare(List<WorldChunk> chunks, ChunkBuildConfig config, boolean rebuild) {
        var records = List.copyOf(chunks);
        try (var arena = Arena.ofConfined()) {
            var stats = NativeStructures.structure(arena, NativeAbi.ChunkBuildStats.SIZE);
            nativeFunctions()
                    .archive()
                    .worldArchivePrepare(
                            handle(),
                            NativeArchiveMemory.records(arena, nativeFunctions(), records),
                            records.size(),
                            NativeArchiveMemory.settings(arena, config),
                            rebuild ? 1 : 0,
                            stats);
            return new ChunkBuildStats(
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.CHUNKS),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.CHUNKS_EVALUATED),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.CHUNKS_REBUILT),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.CHUNKS_REUSED),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.VOLUMES),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.BOUNDARY_VOXELS),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.CONNECTIONS),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.SPATIAL_BUCKETS),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.CANDIDATE_PAIRS_TESTED),
                    stats.get(JAVA_LONG, NativeAbi.ChunkBuildStats.WORKERS_USED));
        }
    }
    /** Reads the indexed native entry.
     * @param index chunk index
     * @return copied registration with an owned data handle the caller must close */
    public WorldChunk chunk(long index) {
        try (var arena = Arena.ofConfined()) {
            var data = arena.allocate(NativeAbi.WorldChunkRecord.SIZE, 8);
            nativeFunctions().archive().worldArchiveGetChunk(handle(), index, data);
            return NativeHandles.adopt(
                    data.get(ADDRESS, NativeAbi.WorldChunkRecord.DATA),
                    h -> new WorldChunk(
                            data.get(JAVA_LONG, NativeAbi.WorldChunkRecord.ID),
                            data.get(JAVA_LONG, NativeAbi.WorldChunkRecord.ESTIMATED_BYTES),
                            new NavigationChunk(nativeFunctions(), h)),
                    nativeFunctions().archive()::chunkDestroy);
        }
    }
    /** Queues an ordered occupancy update.
     * @param delta ordered native update */
    public void addDelta(WorldDelta delta) {
        try (var arena = Arena.ofConfined()) {
            nativeFunctions().archive().worldArchiveAddDelta(handle(), NativeArchiveMemory.delta(arena, delta));
        }
    }
    /** Reads the indexed native entry.
     * @param index delta index
     * @return independently copied delta */
    public WorldDelta delta(long index) {
        try (var arena = Arena.ofConfined()) {
            var data = arena.allocate(NativeAbi.WorldDelta.SIZE, 8);
            nativeFunctions().archive().worldArchiveGetDelta(handle(), index, data, MemorySegment.NULL, 0);
            long count = data.get(JAVA_LONG, NativeAbi.WorldDelta.OCCUPIED_COUNT);
            var points = arena.allocate(Math.multiplyExact(count, NativeAbi.Size.INT3), 4);
            nativeFunctions().archive().worldArchiveGetDelta(handle(), index, data, points, count);
            return new WorldDelta(
                    data.get(JAVA_LONG, NativeAbi.WorldDelta.SEQUENCE),
                    data.get(JAVA_LONG, NativeAbi.WorldDelta.CHUNK),
                    NativeGeometry.readBounds(data, NativeAbi.WorldDelta.BOUNDS),
                    NativeGeometry.readVoxelCoordinates(points, count));
        }
    }
    /** Applies deltas in sequence order. The native archive keeps them for serialization/replay.
     * @return work counters */
    public WorldDeltaStats applyDeltas() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.WorldDeltaStats.SIZE);
            nativeFunctions().archive().worldArchiveApplyDeltas(handle(), data);
            return new WorldDeltaStats(
                    data.get(JAVA_LONG, NativeAbi.WorldDeltaStats.DELTAS_APPLIED),
                    data.get(JAVA_LONG, NativeAbi.WorldDeltaStats.VOLUMES_TOUCHED),
                    data.get(JAVA_LONG, NativeAbi.WorldDeltaStats.VOXELS_CHANGED),
                    data.get(JAVA_LONG, NativeAbi.WorldDeltaStats.HIERARCHY_NODES_TOUCHED));
        }
    }
    /** Installs retained native loaders.
     * @param streaming target system */
    public void install(NavigationStreaming streaming) {
        nativeFunctions().archive().worldArchiveInstall(handle(), handleOf(streaming));
    }
    /** Clears records and deltas; existing independent owners remain alive. */
    public void clear() {
        nativeFunctions().archive().worldArchiveClear(handle());
    }
    /** Returns native-format bytes with checksum.
     * @return native-format bytes with checksum */
    public byte[] toBytes() {
        return NativeArchiveIO.bytes(this, nativeFunctions(), nativeFunctions().archive()::worldArchiveWrite);
    }
    /** Writes without closing or flushing the host stream.
     * @param output destination
     * @throws IOException host I/O failure */
    public void writeTo(OutputStream output) throws IOException {
        NativeArchiveIO.write(this, nativeFunctions(), output, nativeFunctions().archive()::worldArchiveWrite);
    }
}
