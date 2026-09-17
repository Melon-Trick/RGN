package fr.vriege.beyondthestar.navigation.world;

/** Fluent native configuration; defaults match C++. */
public final class WorldArchiveLimitsSetup {
    /** Uses native defaults. */
    public WorldArchiveLimitsSetup() {}

    private final WorldArchiveLimits defaults = WorldArchiveLimits.defaults();
    private long maximumArchiveBytes = defaults.maximumArchiveBytes();
    private long maximumChunks = defaults.maximumChunks();
    private long maximumDeltas = defaults.maximumDeltas();
    private long maximumDeltaVoxels = defaults.maximumDeltaVoxels();
    private ChunkLimits chunkLimits = defaults.chunkLimits();
    /** Sets maximumArchiveBytes.
     * @param value native maximumArchiveBytes
     * @return this setup */
    public WorldArchiveLimitsSetup maximumArchiveBytes(long value) {
        maximumArchiveBytes = value;
        return this;
    }
    /** Sets maximumChunks.
     * @param value native maximumChunks
     * @return this setup */
    public WorldArchiveLimitsSetup maximumChunks(long value) {
        maximumChunks = value;
        return this;
    }
    /** Sets maximumDeltas.
     * @param value native maximumDeltas
     * @return this setup */
    public WorldArchiveLimitsSetup maximumDeltas(long value) {
        maximumDeltas = value;
        return this;
    }
    /** Sets maximumDeltaVoxels.
     * @param value native maximumDeltaVoxels
     * @return this setup */
    public WorldArchiveLimitsSetup maximumDeltaVoxels(long value) {
        maximumDeltaVoxels = value;
        return this;
    }
    /** Sets chunkLimits.
     * @param value native chunkLimits
     * @return this setup */
    public WorldArchiveLimitsSetup chunkLimits(ChunkLimits value) {
        chunkLimits = value;
        return this;
    }
    /** Returns immutable configuration.
     * @return immutable configuration */
    public WorldArchiveLimits config() {
        return new WorldArchiveLimits(
                maximumArchiveBytes, maximumChunks, maximumDeltas, maximumDeltaVoxels, chunkLimits);
    }
}
