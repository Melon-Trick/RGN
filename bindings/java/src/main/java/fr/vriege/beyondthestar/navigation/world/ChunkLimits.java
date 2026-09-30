package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native archive configuration.
 * @param maximumVolumes native maximumVolumes
 * @param maximumBoundaryVoxels native maximumBoundaryVoxels
 * @param maximumAdjacencyEntries native maximumAdjacencyEntries
 * @param maximumVoxelCount native maximumVoxelCount
 * @param maximumOccupiedVoxelCount native maximumOccupiedVoxelCount
 */
public record ChunkLimits(
        long maximumVolumes,
        long maximumBoundaryVoxels,
        long maximumAdjacencyEntries,
        long maximumVoxelCount,
        long maximumOccupiedVoxelCount) {
    /** Validates fields and retains immutable input values. */
    public ChunkLimits {
        if (maximumVolumes <= 0) throw new IllegalArgumentException("invalid maximumVolumes");
        if (maximumBoundaryVoxels <= 0) throw new IllegalArgumentException("invalid maximumBoundaryVoxels");
        if (maximumAdjacencyEntries <= 0) throw new IllegalArgumentException("invalid maximumAdjacencyEntries");
        if (maximumVoxelCount <= 0) throw new IllegalArgumentException("invalid maximumVoxelCount");
        if (maximumOccupiedVoxelCount <= 0) throw new IllegalArgumentException("invalid maximumOccupiedVoxelCount");
    }
    /** Returns native default settings.
     * @return native default settings */
    public static ChunkLimits defaults() {
        return new ChunkLimits(
                NavigationDefaults.Volume.ChunkArchive.MAXIMUM_VOLUMES,
                NavigationDefaults.Volume.ChunkArchive.MAXIMUM_BOUNDARY_VOXELS,
                NavigationDefaults.Volume.ChunkArchive.MAXIMUM_ADJACENCY_ENTRIES,
                NavigationDefaults.Volume.Archive.MAXIMUM_VOXEL_COUNT,
                NavigationDefaults.Volume.Archive.MAXIMUM_OCCUPIED_VOXEL_COUNT);
    }
    /** Applies fluent configuration.
     * @param configure synchronous fluent configuration
     * @return configured immutable settings */
    public static ChunkLimits configure(Consumer<ChunkLimitsSetup> configure) {
        var setup = new ChunkLimitsSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.config();
    }
}
