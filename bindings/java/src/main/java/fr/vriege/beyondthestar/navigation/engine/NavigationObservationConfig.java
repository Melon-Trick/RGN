package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/** Host-observed route policy, independent of physical execution.
 * @param noLocomotion suppress movement commands, fitting and action executors
 * @param replanOnDeviation request a fresh route after leaving its spatial trace
 * @param maximumDeviation tolerated distance from the remaining route
 * @param replanIntervalSeconds minimum observed time between route replacement checks
 */
public record NavigationObservationConfig(
        boolean noLocomotion, boolean replanOnDeviation, float maximumDeviation, float replanIntervalSeconds) {
    /** Validates finite spatial and positive temporal limits. */
    public NavigationObservationConfig {
        if (!Float.isFinite(maximumDeviation)
                || maximumDeviation < 0
                || !Float.isFinite(replanIntervalSeconds)
                || replanIntervalSeconds <= 0) throw new IllegalArgumentException("invalid observation limits");
    }
    /** Default execution policy.
     * @return immutable policy */
    public static NavigationObservationConfig defaults() {
        return new NavigationObservationConfig(
                false,
                false,
                NavigationDefaults.Trajectory.Tracking.MAXIMUM_DEVIATION,
                NavigationDefaults.Runtime.Navigator.REPLAN_CHECK_INTERVAL);
    }
}
