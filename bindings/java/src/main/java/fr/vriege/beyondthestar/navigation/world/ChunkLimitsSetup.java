package fr.vriege.beyondthestar.navigation.world;

/** Fluent native configuration; defaults match C++. */
public final class ChunkLimitsSetup {
    /** Uses native defaults. */
    public ChunkLimitsSetup() {}

    private final ChunkLimits defaults = ChunkLimits.defaults();
    private long maximumVolumes = defaults.maximumVolumes();
    private long maximumBoundaryVoxels = defaults.maximumBoundaryVoxels();
    private long maximumAdjacencyEntries = defaults.maximumAdjacencyEntries();
    private long maximumVoxelCount = defaults.maximumVoxelCount();
    private long maximumOccupiedVoxelCount = defaults.maximumOccupiedVoxelCount();
    /** Sets maximumVolumes.
     * @param value native maximumVolumes
     * @return this setup */
    public ChunkLimitsSetup maximumVolumes(long value) {
        maximumVolumes = value;
        return this;
    }
    /** Sets maximumBoundaryVoxels.
     * @param value native maximumBoundaryVoxels
     * @return this setup */
    public ChunkLimitsSetup maximumBoundaryVoxels(long value) {
        maximumBoundaryVoxels = value;
        return this;
    }
    /** Sets maximumAdjacencyEntries.
     * @param value native maximumAdjacencyEntries
     * @return this setup */
    public ChunkLimitsSetup maximumAdjacencyEntries(long value) {
        maximumAdjacencyEntries = value;
        return this;
    }
    /** Sets maximumVoxelCount.
     * @param value native maximumVoxelCount
     * @return this setup */
    public ChunkLimitsSetup maximumVoxelCount(long value) {
        maximumVoxelCount = value;
        return this;
    }
    /** Sets maximumOccupiedVoxelCount.
     * @param value native maximumOccupiedVoxelCount
     * @return this setup */
    public ChunkLimitsSetup maximumOccupiedVoxelCount(long value) {
        maximumOccupiedVoxelCount = value;
        return this;
    }
    /** Returns immutable configuration.
     * @return immutable configuration */
    public ChunkLimits config() {
        return new ChunkLimits(
                maximumVolumes,
                maximumBoundaryVoxels,
                maximumAdjacencyEntries,
                maximumVoxelCount,
                maximumOccupiedVoxelCount);
    }
}
