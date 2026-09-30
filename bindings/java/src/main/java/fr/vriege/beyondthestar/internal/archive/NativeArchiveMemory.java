package fr.vriege.beyondthestar.internal.archive;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.ChunkBoundary;
import fr.vriege.beyondthestar.navigation.world.ChunkBuildConfig;
import fr.vriege.beyondthestar.navigation.world.ChunkLimits;
import fr.vriege.beyondthestar.navigation.world.WorldArchiveLimits;
import fr.vriege.beyondthestar.navigation.world.WorldChunk;
import fr.vriege.beyondthestar.navigation.world.WorldDelta;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Bounded copies of native archive descriptors; no archive format or topology algorithm. */
public final class NativeArchiveMemory {
    private NativeArchiveMemory() {}

    public static MemorySegment limits(Arena arena, ChunkLimits config) {
        var out = NativeStructures.structure(arena, NativeAbi.ChunkLimits.SIZE);
        out.set(JAVA_LONG, NativeAbi.ChunkLimits.MAXIMUM_VOLUMES, config.maximumVolumes());
        out.set(JAVA_LONG, NativeAbi.ChunkLimits.MAXIMUM_BOUNDARY_VOXELS, config.maximumBoundaryVoxels());
        out.set(JAVA_LONG, NativeAbi.ChunkLimits.MAXIMUM_ADJACENCY_ENTRIES, config.maximumAdjacencyEntries());
        out.set(JAVA_LONG, NativeAbi.ChunkLimits.MAXIMUM_VOXEL_COUNT, config.maximumVoxelCount());
        out.set(JAVA_LONG, NativeAbi.ChunkLimits.MAXIMUM_OCCUPIED_VOXEL_COUNT, config.maximumOccupiedVoxelCount());
        return out;
    }

    public static MemorySegment limits(Arena arena, WorldArchiveLimits config) {
        var out = NativeStructures.structure(arena, NativeAbi.WorldArchiveLimits.SIZE);
        out.set(JAVA_LONG, NativeAbi.WorldArchiveLimits.MAXIMUM_ARCHIVE_BYTES, config.maximumArchiveBytes());
        out.set(JAVA_LONG, NativeAbi.WorldArchiveLimits.MAXIMUM_CHUNKS, config.maximumChunks());
        out.set(JAVA_LONG, NativeAbi.WorldArchiveLimits.MAXIMUM_DELTAS, config.maximumDeltas());
        out.set(JAVA_LONG, NativeAbi.WorldArchiveLimits.MAXIMUM_DELTA_VOXELS, config.maximumDeltaVoxels());
        out.asSlice(NativeAbi.WorldArchiveLimits.CHUNK_LIMITS, NativeAbi.ChunkLimits.SIZE)
                .copyFrom(limits(arena, config.chunkLimits()));
        return out;
    }

    public static MemorySegment settings(Arena arena, ChunkBuildConfig config) {
        var out = NativeStructures.structure(arena, NativeAbi.ChunkBuildSettings.SIZE);
        out.set(JAVA_FLOAT, NativeAbi.ChunkBuildSettings.MAXIMUM_CONNECTION_GAP, config.maximumConnectionGap());
        out.set(
                JAVA_LONG,
                NativeAbi.ChunkBuildSettings.MAXIMUM_BOUNDARY_VOXELS_PER_CHUNK,
                config.maximumBoundaryVoxelsPerChunk());
        out.set(
                JAVA_LONG,
                NativeAbi.ChunkBuildSettings.MAXIMUM_NEIGHBOURS_PER_VOXEL,
                config.maximumNeighboursPerVoxel());
        out.set(JAVA_LONG, NativeAbi.ChunkBuildSettings.WORKER_COUNT, config.workerCount());
        return out;
    }

    public static MemorySegment records(Arena arena, NativeFunctions runtime, List<WorldChunk> records) {
        var out = arena.allocate(Math.multiplyExact((long) records.size(), NativeAbi.WorldChunkRecord.SIZE), 8);
        for (int i = 0; i < records.size(); i++) {
            var item = records.get(i);
            var slot = out.asSlice((long) i * NativeAbi.WorldChunkRecord.SIZE, NativeAbi.WorldChunkRecord.SIZE);
            slot.set(JAVA_LONG, NativeAbi.WorldChunkRecord.ID, item.id());
            slot.set(JAVA_LONG, NativeAbi.WorldChunkRecord.ESTIMATED_BYTES, item.estimatedBytes());
            item.data().borrow(runtime, h -> {
                slot.set(ADDRESS, NativeAbi.WorldChunkRecord.DATA, h);
                return null;
            });
        }
        return out;
    }

    public static MemorySegment delta(Arena arena, WorldDelta value) {
        var out = arena.allocate(NativeAbi.WorldDelta.SIZE, 8);
        out.set(JAVA_LONG, NativeAbi.WorldDelta.SEQUENCE, value.sequence());
        out.set(JAVA_LONG, NativeAbi.WorldDelta.CHUNK, value.chunk());
        NativeGeometry.writeBounds(out, NativeAbi.WorldDelta.BOUNDS, value.bounds());
        out.set(JAVA_LONG, NativeAbi.WorldDelta.OCCUPIED_COUNT, value.occupied().size());
        out.set(ADDRESS, NativeAbi.WorldDelta.OCCUPIED, NativeGeometry.writeVoxelCoordinates(arena, value.occupied()));
        return out;
    }

    public static MemorySegment boundaries(Arena arena, List<ChunkBoundary> items) {
        var out = arena.allocate(Math.multiplyExact((long) items.size(), NativeAbi.ChunkBoundaryVoxel.SIZE), 8);
        for (int i = 0; i < items.size(); i++) {
            var item = items.get(i);
            var slot = out.asSlice((long) i * NativeAbi.ChunkBoundaryVoxel.SIZE, NativeAbi.ChunkBoundaryVoxel.SIZE);
            slot.set(JAVA_LONG, NativeAbi.ChunkBoundaryVoxel.SPATIAL_CODE, item.spatialCode());
            slot.set(JAVA_LONG, NativeAbi.ChunkBoundaryVoxel.VOLUME_INDEX, item.volumeIndex());
            slot.set(JAVA_INT, NativeAbi.ChunkBoundaryVoxel.LAYER, item.layer());
            slot.set(JAVA_INT, NativeAbi.ChunkBoundaryVoxel.BOUNDARY_FACES, item.faces());
            slot.set(JAVA_INT, NativeAbi.ChunkBoundaryVoxel.NAVIGABLE, item.navigable() ? 1 : 0);
            slot.set(
                    JAVA_LONG,
                    NativeAbi.ChunkBoundaryVoxel.ADJACENCY_COUNT,
                    item.adjacent().size());
            var adjacent = arena.allocate(
                    Math.multiplyExact((long) item.adjacent().size(), NativeAbi.ChunkAdjacentVoxel.SIZE), 8);
            for (int j = 0; j < item.adjacent().size(); j++) {
                var next = item.adjacent().get(j);
                long base = (long) j * NativeAbi.ChunkAdjacentVoxel.SIZE;
                adjacent.set(JAVA_LONG, base + NativeAbi.ChunkAdjacentVoxel.VOLUME, next.volume());
                adjacent.set(JAVA_LONG, base + NativeAbi.ChunkAdjacentVoxel.SPATIAL_CODE, next.spatialCode());
            }
            slot.set(ADDRESS, NativeAbi.ChunkBoundaryVoxel.ADJACENT, adjacent);
        }
        return out;
    }

    public static ChunkBoundary boundary(MemorySegment data, MemorySegment adjacent) {
        long size = data.get(JAVA_LONG, NativeAbi.ChunkBoundaryVoxel.ADJACENCY_COUNT);
        var entries = new ArrayList<ChunkBoundary.Adjacent>(Math.toIntExact(size));
        for (long i = 0; i < size; i++)
            entries.add(new ChunkBoundary.Adjacent(
                    adjacent.get(
                            JAVA_LONG, i * NativeAbi.ChunkAdjacentVoxel.SIZE + NativeAbi.ChunkAdjacentVoxel.VOLUME),
                    adjacent.get(
                            JAVA_LONG,
                            i * NativeAbi.ChunkAdjacentVoxel.SIZE + NativeAbi.ChunkAdjacentVoxel.SPATIAL_CODE)));
        return new ChunkBoundary(
                data.get(JAVA_LONG, NativeAbi.ChunkBoundaryVoxel.SPATIAL_CODE),
                data.get(JAVA_LONG, NativeAbi.ChunkBoundaryVoxel.VOLUME_INDEX),
                data.get(JAVA_INT, NativeAbi.ChunkBoundaryVoxel.LAYER),
                data.get(JAVA_INT, NativeAbi.ChunkBoundaryVoxel.BOUNDARY_FACES),
                data.get(JAVA_INT, NativeAbi.ChunkBoundaryVoxel.NAVIGABLE) != 0,
                entries);
    }
}
