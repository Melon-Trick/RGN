package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;

/** Surface runtime residency and connection policy.
 * @param maximumLoadedTiles resident tile limit
 * @param memoryBudgetBytes sum of estimated bytes, not total RSS
 * @param transitions automatic inter-tile connection policy */
public record SurfaceStreamingConfig(
        long maximumLoadedTiles, long memoryBudgetBytes, TransitionGenerationConfig transitions) {
    /** Validates budgets and the retained policy. */
    public SurfaceStreamingConfig {
        Objects.requireNonNull(transitions);
        if (maximumLoadedTiles <= 0 || memoryBudgetBytes <= 0)
            throw new IllegalArgumentException("invalid Surface budget");
    }
    /** Native default residency policy.
     * @return configuration */
    public static SurfaceStreamingConfig defaults() {
        return new SurfaceStreamingConfig(
                NavigationDefaults.Surface.Streaming.MAXIMUM_LOADED_TILES,
                NavigationDefaults.Surface.Streaming.MEMORY_BUDGET_BYTES,
                TransitionGenerationConfig.defaults());
    }
}
