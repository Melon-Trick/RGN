package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native archive configuration.
 * @param maximumArchiveBytes native maximumArchiveBytes
 * @param maximumChunks native maximumChunks
 * @param maximumDeltas native maximumDeltas
 * @param maximumDeltaVoxels native maximumDeltaVoxels
 * @param chunkLimits native chunkLimits
 */
public record WorldArchiveLimits(
        long maximumArchiveBytes,
        long maximumChunks,
        long maximumDeltas,
        long maximumDeltaVoxels,
        ChunkLimits chunkLimits) {
    /** Validates fields and retains immutable input values. */
    public WorldArchiveLimits {
        if (maximumArchiveBytes <= 0) throw new IllegalArgumentException("invalid maximumArchiveBytes");
        if (maximumChunks <= 0) throw new IllegalArgumentException("invalid maximumChunks");
        if (maximumDeltas <= 0) throw new IllegalArgumentException("invalid maximumDeltas");
        if (maximumDeltaVoxels <= 0) throw new IllegalArgumentException("invalid maximumDeltaVoxels");
        Objects.requireNonNull(chunkLimits);
    }
    /** Returns native default settings.
     * @return native default settings */
    public static WorldArchiveLimits defaults() {
        return new WorldArchiveLimits(
                NavigationDefaults.Volume.WorldArchive.MAXIMUM_ARCHIVE_BYTES,
                NavigationDefaults.Volume.WorldArchive.MAXIMUM_CHUNKS,
                NavigationDefaults.Volume.WorldArchive.MAXIMUM_DELTAS,
                NavigationDefaults.Volume.WorldArchive.MAXIMUM_DELTA_VOXELS,
                ChunkLimits.defaults());
    }
    /** Applies fluent configuration.
     * @param configure synchronous fluent configuration
     * @return configured immutable settings */
    public static WorldArchiveLimits configure(Consumer<WorldArchiveLimitsSetup> configure) {
        var setup = new WorldArchiveLimitsSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.config();
    }
}
