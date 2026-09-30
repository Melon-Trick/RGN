package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/** Native residency limits. Byte budget is the sum of host estimates, not total process memory.
 * @param maximumLoadedChunks positive chunk count
 * @param memoryBudgetBytes positive estimated byte budget
 * @param maximumConnectionGap nonnegative world-space connection tolerance */
public record StreamingConfig(long maximumLoadedChunks, long memoryBudgetBytes, float maximumConnectionGap) {
    /** Checks native configuration constraints. */
    public StreamingConfig {
        if (maximumLoadedChunks <= 0
                || memoryBudgetBytes <= 0
                || !Float.isFinite(maximumConnectionGap)
                || maximumConnectionGap < 0) throw new IllegalArgumentException("invalid streaming limits");
    }
    /** Native defaults.
     * @return residency defaults */
    public static StreamingConfig defaults() {
        return new StreamingConfig(
                NavigationDefaults.Volume.Streaming.MAXIMUM_LOADED_CHUNKS,
                NavigationDefaults.Volume.Streaming.MEMORY_BUDGET_BYTES,
                NavigationDefaults.Volume.Streaming.MAXIMUM_CONNECTION_GAP);
    }
}
