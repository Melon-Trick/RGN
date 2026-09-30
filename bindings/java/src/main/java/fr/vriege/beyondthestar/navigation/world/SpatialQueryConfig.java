package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;
import java.util.Objects;
import java.util.function.Consumer;

/** Native spatial query limits, in volume coordinates.
 * @param agentRadius clearance radius
 * @param maximumProjectionDistance maximum distance from the requested position
 * @param maximumVisitedVoxels positive projection work limit
 * @param randomAttemptBudget positive sampling attempt limit
 * @param randomSeed deterministic seed, preserving all 64 bits
 * @param scratchBudget optional projection scratch ledger; excludes returned vectors and clearance caches */
public record SpatialQueryConfig(
        float agentRadius,
        float maximumProjectionDistance,
        long maximumVisitedVoxels,
        long randomAttemptBudget,
        long randomSeed,
        RetainedMemoryBudget scratchBudget) {
    /** Validates native limits. */
    public SpatialQueryConfig {
        if (!Float.isFinite(agentRadius)
                || agentRadius < 0
                || !Float.isFinite(maximumProjectionDistance)
                || maximumProjectionDistance < 0
                || maximumVisitedVoxels <= 0
                || randomAttemptBudget <= 0) throw new IllegalArgumentException("invalid spatial query limits");
    }
    /** Uses shared native defaults.
     * @return default limits */
    public static SpatialQueryConfig defaults() {
        return new SpatialQueryConfig(
                0,
                NavigationDefaults.Volume.Query.MAXIMUM_PROJECTION_DISTANCE,
                NavigationDefaults.Volume.Query.MAXIMUM_VISITED_VOXELS,
                NavigationDefaults.Volume.Query.RANDOM_ATTEMPT_BUDGET,
                NavigationDefaults.Volume.Query.RANDOM_SEED,
                null);
    }
    /** Configures limits without a terminal builder operation.
     * @param configure synchronous setup
     * @return immutable limits */
    public static SpatialQueryConfig configure(Consumer<SpatialQuerySetup> configure) {
        var setup = new SpatialQuerySetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
