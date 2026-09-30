package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native reservation settings.
 * @param maximumAgents maximumAgents
 * @param maximumPoints maximumPoints
 * @param delayStepSeconds departure delay increment
 * @param maximumDelaySteps maximum delay attempts after the original departure
 */
public record ReservationConfig(
        long maximumAgents, long maximumPoints, double delayStepSeconds, long maximumDelaySteps) {
    /** Validates and retains the supplied record components. */
    public ReservationConfig {
        if (maximumAgents <= 0
                || maximumPoints < 2
                || !Double.isFinite(delayStepSeconds)
                || delayStepSeconds <= 0
                || maximumDelaySteps < 0) throw new IllegalArgumentException("invalid reservation settings");
    }
    /**
     * Shared native defaults.
     * @return defaults
     */
    public static ReservationConfig defaults() {
        return new ReservationConfig(
                NavigationDefaults.Pathfinding.Reservations.MAXIMUM_AGENTS,
                NavigationDefaults.Pathfinding.Reservations.MAXIMUM_POINTS,
                NavigationDefaults.Pathfinding.Reservations.DELAY_STEP_SECONDS,
                NavigationDefaults.Pathfinding.Reservations.MAXIMUM_DELAY_STEPS);
    }
    /**
     * Applies fluent configuration.
     * @param configure callback
     * @return settings
     */
    public static ReservationConfig configure(Consumer<ReservationSetup> configure) {
        var setup = new ReservationSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
