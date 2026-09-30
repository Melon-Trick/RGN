package fr.vriege.beyondthestar.navigation.tactical;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Shared native tactical configuration.
 * @param maximumEnumeratedVoxels native maximumEnumeratedVoxels
 * @param maximumRegions native maximumRegions
 * @param maximumVisibilityPairs native maximumVisibilityPairs
 * @param buildVisibility native buildVisibility
 */
public record TacticalConfig(
        long maximumEnumeratedVoxels, long maximumRegions, long maximumVisibilityPairs, boolean buildVisibility) {
    /** Checks representable parameters; zero construction budgets retain native diagnostic semantics. */
    public TacticalConfig {
        if (maximumEnumeratedVoxels < 0 || maximumRegions < 0 || maximumVisibilityPairs < 0)
            throw new IllegalArgumentException("negative tactical budget");
    }
    /** Shared native defaults.
     * @return immutable settings */
    public static TacticalConfig defaults() {
        return new TacticalConfig(
                NavigationDefaults.Planning.Tactical.MAXIMUM_ENUMERATED_VOXELS,
                NavigationDefaults.Planning.Tactical.MAXIMUM_REGIONS,
                NavigationDefaults.Planning.Tactical.MAXIMUM_VISIBILITY_PAIRS,
                NavigationDefaults.Planning.Tactical.BUILD_VISIBILITY);
    }
    /** Applies fluent configuration.
     * @param configure synchronous setup
     * @return immutable settings */
    public static TacticalConfig configure(Consumer<TacticalSetup> configure) {
        var setup = new TacticalSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
