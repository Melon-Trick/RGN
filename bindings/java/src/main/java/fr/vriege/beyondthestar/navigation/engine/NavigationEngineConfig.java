package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.internal.NavigationDefaults;

/**
 * Bounded process-local policy for one high-level navigation engine.
 *
 * @param maximumDiagnosticRecords maximum native diagnostic records retained by the engine
 */
public record NavigationEngineConfig(long maximumDiagnosticRecords) {
    /** Validates the diagnostic retention bound. */
    public NavigationEngineConfig {
        if (maximumDiagnosticRecords <= 0) {
            throw new IllegalArgumentException("maximumDiagnosticRecords must be positive");
        }
    }

    /**
     * Returns production defaults.
     *
     * @return configuration retaining at most 4096 records
     */
    public static NavigationEngineConfig defaults() {
        return new NavigationEngineConfig(NavigationDefaults.Runtime.Engine.MAXIMUM_DIAGNOSTIC_RECORDS);
    }
}
