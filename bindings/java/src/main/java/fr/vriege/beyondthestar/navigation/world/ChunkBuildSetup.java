package fr.vriege.beyondthestar.navigation.world;

/** Fluent native configuration; defaults match C++. */
public final class ChunkBuildSetup {
    /** Uses native defaults. */
    public ChunkBuildSetup() {}

    private final ChunkBuildConfig defaults = ChunkBuildConfig.defaults();
    private float maximumConnectionGap = defaults.maximumConnectionGap();
    private long maximumBoundaryVoxelsPerChunk = defaults.maximumBoundaryVoxelsPerChunk();
    private long maximumNeighboursPerVoxel = defaults.maximumNeighboursPerVoxel();
    private long workerCount = defaults.workerCount();
    /** Sets maximumConnectionGap.
     * @param value native maximumConnectionGap
     * @return this setup */
    public ChunkBuildSetup maximumConnectionGap(float value) {
        maximumConnectionGap = value;
        return this;
    }
    /** Sets maximumBoundaryVoxelsPerChunk.
     * @param value native maximumBoundaryVoxelsPerChunk
     * @return this setup */
    public ChunkBuildSetup maximumBoundaryVoxelsPerChunk(long value) {
        maximumBoundaryVoxelsPerChunk = value;
        return this;
    }
    /** Sets maximumNeighboursPerVoxel.
     * @param value native maximumNeighboursPerVoxel
     * @return this setup */
    public ChunkBuildSetup maximumNeighboursPerVoxel(long value) {
        maximumNeighboursPerVoxel = value;
        return this;
    }
    /** Sets workerCount.
     * @param value native workerCount
     * @return this setup */
    public ChunkBuildSetup workerCount(long value) {
        workerCount = value;
        return this;
    }
    /** Returns immutable configuration.
     * @return immutable configuration */
    public ChunkBuildConfig config() {
        return new ChunkBuildConfig(
                maximumConnectionGap, maximumBoundaryVoxelsPerChunk, maximumNeighboursPerVoxel, workerCount);
    }
}
