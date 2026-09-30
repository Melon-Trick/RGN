package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native ContextConfig policy; semantic validation is performed by the native solver.
 * @param timeStep simulation step in seconds, positive
 * @param predictionTime context prediction horizon in seconds
 * @param wallPadding extra wall clearance in world units
 * @param pathWeight weight of preferred velocity
 * @param velocityContinuityWeight weight of velocity continuity
 * @param stuckSpeedThreshold speed below which progress is considered stalled
 * @param stuckDuration seconds before entering recovery
 * @param recoveryDuration duration of recovery in seconds
 * @param maximumNeighbours positive bound on considered neighbours
 * @param defaultPair default pairwise social policy
 */
public record ContextConfig(
        float timeStep,
        float predictionTime,
        float wallPadding,
        float pathWeight,
        float velocityContinuityWeight,
        float stuckSpeedThreshold,
        float stuckDuration,
        float recoveryDuration,
        long maximumNeighbours,
        PairParameters defaultPair) {
    /** Checks required value objects. */
    public ContextConfig {
        if (maximumNeighbours <= 0) throw new IllegalArgumentException("maximumNeighbours must be positive");

        Objects.requireNonNull(defaultPair, "defaultPair");
    }
    /** Returns the shared default policy.
     * @return native default policy */
    public static ContextConfig defaults() {
        return new ContextConfig(
                NavigationDefaults.Avoidance.Context.TIME_STEP,
                NavigationDefaults.Avoidance.Context.PREDICTION_TIME,
                NavigationDefaults.Avoidance.Context.WALL_PADDING,
                NavigationDefaults.Avoidance.Context.PATH_WEIGHT,
                NavigationDefaults.Avoidance.Context.VELOCITY_CONTINUITY_WEIGHT,
                NavigationDefaults.Avoidance.Context.STUCK_SPEED_THRESHOLD,
                NavigationDefaults.Avoidance.Context.STUCK_DURATION,
                NavigationDefaults.Avoidance.Context.RECOVERY_DURATION,
                NavigationDefaults.Avoidance.Context.MAXIMUM_NEIGHBOURS,
                PairParameters.defaults());
    }
    /** Configures an immutable policy without a terminal build call.
     * @param configure field changes
     * @return configured policy
     */
    public static ContextConfig configured(Consumer<ContextSetup> configure) {
        var setup = new ContextSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
