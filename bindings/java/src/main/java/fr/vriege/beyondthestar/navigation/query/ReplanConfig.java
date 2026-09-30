package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native local-to-global repair limits.
 * @param maximumValidatedSegments positive suffix validation budget
 * @param maximumRepairCandidates positive rejoin candidate budget
 * @param enablePartialReplan try partial repair before a full search */
public record ReplanConfig(long maximumValidatedSegments, long maximumRepairCandidates, boolean enablePartialReplan) {
    /** Validates positive budgets. */
    public ReplanConfig {
        if (maximumValidatedSegments <= 0 || maximumRepairCandidates <= 0)
            throw new IllegalArgumentException("positive repair budgets required");
    }
    /** Shared historical defaults.
     * @return native defaults */
    public static ReplanConfig defaults() {
        return new ReplanConfig(
                NavigationDefaults.Planning.Repair.MAXIMUM_VALIDATED_SEGMENTS,
                NavigationDefaults.Planning.Repair.MAXIMUM_REPAIR_CANDIDATES,
                NavigationDefaults.Planning.Repair.ENABLE_PARTIAL_REPLAN);
    }
    /** Applies settings without a terminal builder operation.
     * @param configure synchronous setup
     * @return immutable configuration */
    public static ReplanConfig configure(Consumer<ReplanSetup> configure) {
        var setup = new ReplanSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
