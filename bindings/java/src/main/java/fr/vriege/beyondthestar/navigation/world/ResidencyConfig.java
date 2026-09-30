package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Shared native residency values. Pins remain subject to budgets.
 * @param predictionSeconds native predictionSeconds
 * @param retentionDistance native retentionDistance
 * @param rebuildCostWeight native rebuildCostWeight
 * @param evictUnderPressure native evictUnderPressure */
public record ResidencyConfig(
        float predictionSeconds, float retentionDistance, float rebuildCostWeight, boolean evictUnderPressure) {
    /** Validates finite nonnegative values. */
    public ResidencyConfig {
        if (!Float.isFinite(predictionSeconds) || predictionSeconds < 0)
            throw new IllegalArgumentException("invalid predictionSeconds");
        if (!Float.isFinite(retentionDistance) || retentionDistance < 0)
            throw new IllegalArgumentException("invalid retentionDistance");
        if (!Float.isFinite(rebuildCostWeight) || rebuildCostWeight < 0)
            throw new IllegalArgumentException("invalid rebuildCostWeight");
    }
    /** Default disabled policy.
     * @return defaults */
    public static ResidencyConfig defaults() {
        return new ResidencyConfig(
                NavigationDefaults.Runtime.Residency.PREDICTION_SECONDS,
                NavigationDefaults.Runtime.Residency.RETENTION_DISTANCE,
                NavigationDefaults.Runtime.Residency.REBUILD_COST_WEIGHT,
                NavigationDefaults.Runtime.Residency.EVICT_UNDER_PRESSURE);
    }
    /** Configures values with fluent setters.
     * @param configure callback
     * @return validated values */
    public static ResidencyConfig configure(Consumer<ResidencySetup> configure) {
        var setup = new ResidencySetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
