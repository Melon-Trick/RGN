package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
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
import java.util.Optional;

/** Owned streamable group retaining its native Volume owners. */
@SuppressWarnings("exports")
public final class NavigationChunk extends NativeResource {
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param handle owned chunk
     * @hidden */
    public NavigationChunk(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Returns independent native-format bytes.
     * @return independent native-format bytes */
    public byte[] toBytes() {
        return NativeArchiveIO.bytes(this, nativeFunctions(), nativeFunctions().archive()::chunkWrite);
    }
    /** Writes without closing or flushing the host stream.
     * @param output destination
     * @throws IOException host I/O failure */
    public void writeTo(OutputStream output) throws IOException {
        NativeArchiveIO.write(this, nativeFunctions(), output, nativeFunctions().archive()::chunkWrite);
    }
    /** Returns copied metadata.
     * @return copied metadata */
    public ChunkInfo info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.ChunkInfo.SIZE);
            nativeFunctions().archive().chunkGetInfo(handle(), data);
            return new ChunkInfo(
                    data.get(JAVA_LONG, NativeAbi.ChunkInfo.VOLUME_COUNT),
                    data.get(JAVA_LONG, NativeAbi.ChunkInfo.BOUNDARY_COUNT),
                    data.get(JAVA_INT, NativeAbi.ChunkInfo.HAS_BOUNDS) == 0
                            ? Optional.empty()
                            : Optional.of(NativeGeometry.readBounds(data, NativeAbi.ChunkInfo.BOUNDS)));
        }
    }
    /** Reads the indexed native entry.
     * @param index volume index
     * @return independently owned volume handle; shared native payload */
    public NavigationVolume volume(long index) {
        return NativeHandles.create(
                arena -> nativeFunctions().archive().chunkGetVolume(handle(), index, arena),
                h -> new NavigationVolume(nativeFunctions(), h),
                nativeFunctions().volume()::volumeDestroy);
    }
    /** Retains another volume owner.
     * @param volume unique native volume */
    public void addVolume(NavigationVolume volume) {
        nativeFunctions().archive().chunkAddVolume(handle(), handleOf(volume));
    }
    /** Removes volumes and dependent boundary data. */
    public void clearVolumes() {
        nativeFunctions().archive().chunkClearVolumes(handle());
    }
    /** Replaces boundary metadata after native structural validation.
     * @param boundaries native boundary list */
    public void boundaries(List<ChunkBoundary> boundaries) {
        var items = List.copyOf(boundaries);
        try (var arena = Arena.ofConfined()) {
            nativeFunctions()
                    .archive()
                    .chunkSetBoundaries(handle(), NativeArchiveMemory.boundaries(arena, items), items.size());
        }
    }
    /** Reads the indexed native entry.
     * @param index boundary index
     * @return copied boundary and adjacency */
    public ChunkBoundary boundary(long index) {
        try (var arena = Arena.ofConfined()) {
            var data = arena.allocate(NativeAbi.ChunkBoundaryVoxel.SIZE, 8);
            nativeFunctions().archive().chunkGetBoundary(handle(), index, data, MemorySegment.NULL, 0);
            long count = data.get(JAVA_LONG, NativeAbi.ChunkBoundaryVoxel.ADJACENCY_COUNT);
            var adjacent = arena.allocate(Math.multiplyExact(count, NativeAbi.ChunkAdjacentVoxel.SIZE), 8);
            nativeFunctions().archive().chunkGetBoundary(handle(), index, data, adjacent, count);
            return NativeArchiveMemory.boundary(data, adjacent);
        }
    }
    /** Applies native incremental occupancy repair.
     * @param area world area
     * @param occupied local coordinates
     * @return work counters */
    public ChunkUpdateStats replaceOccupied(Bounds3 area, List<VoxelCoordinate> occupied) {
        var points = List.copyOf(occupied);
        try (var arena = Arena.ofConfined()) {
            var bounds = arena.allocate(NativeAbi.Size.AABB, 4);
            NativeGeometry.writeBounds(bounds, 0, area);
            var stats = NativeStructures.structure(arena, NativeAbi.ChunkUpdateStats.SIZE);
            nativeFunctions()
                    .archive()
                    .chunkReplaceOccupied(
                            handle(),
                            bounds,
                            NativeGeometry.writeVoxelCoordinates(arena, points),
                            points.size(),
                            stats);
            return new ChunkUpdateStats(
                    stats.get(JAVA_LONG, NativeAbi.ChunkUpdateStats.VOLUMES_TOUCHED),
                    stats.get(JAVA_LONG, NativeAbi.ChunkUpdateStats.VOXELS_CHANGED),
                    stats.get(JAVA_LONG, NativeAbi.ChunkUpdateStats.HIERARCHY_NODES_TOUCHED));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().archive().chunkDestroy(current);
    }
}
