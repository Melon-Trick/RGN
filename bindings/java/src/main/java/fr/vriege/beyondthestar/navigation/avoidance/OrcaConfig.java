package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native OrcaConfig policy; semantic validation is performed by the native solver.
 * @param timeStep simulation step in seconds, positive
 * @param neighbourDistance neighbour search radius in world units
 * @param maximumNeighbours positive bound on considered neighbours
 * @param timeHorizon prediction horizon in seconds, positive
 * @param defaultRadius default sphere radius in world units
 * @param defaultMaximumSpeed default speed in world units per second
 */
public record OrcaConfig(
        float timeStep,
        float neighbourDistance,
        long maximumNeighbours,
        float timeHorizon,
        float defaultRadius,
        float defaultMaximumSpeed) {
    /** Validates the native unsigned neighbour count. */
    public OrcaConfig {
        if (maximumNeighbours <= 0) throw new IllegalArgumentException("maximumNeighbours must be positive");
    }
    /** Returns the shared default policy.
     * @return native default policy */
    public static OrcaConfig defaults() {
        return new OrcaConfig(
                NavigationDefaults.Avoidance.Orca.TIME_STEP,
                NavigationDefaults.Avoidance.Orca.NEIGHBOUR_DISTANCE,
                NavigationDefaults.Avoidance.Orca.MAXIMUM_NEIGHBOURS,
                NavigationDefaults.Avoidance.Orca.TIME_HORIZON,
                NavigationDefaults.Avoidance.Orca.DEFAULT_RADIUS,
                NavigationDefaults.Avoidance.Orca.DEFAULT_MAXIMUM_SPEED);
    }
    /** Configures an immutable policy without a terminal build call.
     * @param configure field changes
     * @return configured policy
     */
    public static OrcaConfig configured(Consumer<OrcaSetup> configure) {
        var setup = new OrcaSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
