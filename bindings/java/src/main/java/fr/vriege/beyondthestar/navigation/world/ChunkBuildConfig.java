package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native archive configuration.
 * @param maximumConnectionGap native maximumConnectionGap
 * @param maximumBoundaryVoxelsPerChunk native maximumBoundaryVoxelsPerChunk
 * @param maximumNeighboursPerVoxel native maximumNeighboursPerVoxel
 * @param workerCount native workerCount
 */
public record ChunkBuildConfig(
        float maximumConnectionGap,
        long maximumBoundaryVoxelsPerChunk,
        long maximumNeighboursPerVoxel,
        long workerCount) {
    /** Validates fields and retains immutable input values. */
    public ChunkBuildConfig {
        if (!Float.isFinite(maximumConnectionGap) || maximumConnectionGap < 0)
            throw new IllegalArgumentException("invalid maximumConnectionGap");
        if (maximumBoundaryVoxelsPerChunk <= 0)
            throw new IllegalArgumentException("invalid maximumBoundaryVoxelsPerChunk");
        if (maximumNeighboursPerVoxel <= 0) throw new IllegalArgumentException("invalid maximumNeighboursPerVoxel");
        if (workerCount < 0 || workerCount > 256) throw new IllegalArgumentException("invalid workerCount");
    }
    /** Returns native default settings.
     * @return native default settings */
    public static ChunkBuildConfig defaults() {
        return new ChunkBuildConfig(
                NavigationDefaults.Volume.ChunkBuild.MAXIMUM_CONNECTION_GAP,
                NavigationDefaults.Volume.ChunkBuild.MAXIMUM_BOUNDARY_VOXELS_PER_CHUNK,
                NavigationDefaults.Volume.ChunkBuild.MAXIMUM_NEIGHBOURS_PER_VOXEL,
                NavigationDefaults.Volume.ChunkBuild.WORKER_COUNT);
    }
    /** Applies fluent configuration.
     * @param configure synchronous fluent configuration
     * @return configured immutable settings */
    public static ChunkBuildConfig configure(Consumer<ChunkBuildSetup> configure) {
        var setup = new ChunkBuildSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.config();
    }
}
