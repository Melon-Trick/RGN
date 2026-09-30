package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native PairParameters policy; semantic validation is performed by the native solver.
 * @param avoidanceWeight collision prediction weight
 * @param repulsionWeight separation weight
 * @param cohesionWeight attraction weight
 * @param repulsionDistance separation distance in world units
 * @param cohesionDistance cohesion distance in world units
 * @param ignore whether this directed pair ignores interaction costs
 */
public record PairParameters(
        float avoidanceWeight,
        float repulsionWeight,
        float cohesionWeight,
        float repulsionDistance,
        float cohesionDistance,
        boolean ignore) {
    /** Returns the shared default policy.
     * @return native default policy */
    public static PairParameters defaults() {
        return new PairParameters(
                NavigationDefaults.Avoidance.Pair.AVOIDANCE_WEIGHT,
                NavigationDefaults.Avoidance.Pair.REPULSION_WEIGHT,
                NavigationDefaults.Avoidance.Pair.COHESION_WEIGHT,
                NavigationDefaults.Avoidance.Pair.REPULSION_DISTANCE,
                NavigationDefaults.Avoidance.Pair.COHESION_DISTANCE,
                false);
    }
    /** Configures an immutable policy without a terminal build call.
     * @param configure field changes
     * @return configured policy
     */
    public static PairParameters configured(Consumer<PairSetup> configure) {
        var setup = new PairSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
