package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native OrcaAgentConfig policy; semantic validation is performed by the native solver.
 * @param shape native collision shape
 * @param neighbourDistance neighbour search radius in world units
 * @param timeHorizon prediction horizon in seconds, positive
 * @param maximumSpeed maximum speed in world units per second
 * @param velocity initial observed velocity
 * @param velocityPlaneNormal zero for spatial avoidance; otherwise preserve preferred velocity along this normal
 * @param maximumNeighbours positive bound on considered neighbours
 */
public record OrcaAgentConfig(
        NavigationShape shape,
        float neighbourDistance,
        float timeHorizon,
        float maximumSpeed,
        Vec3 velocity,
        long maximumNeighbours,
        Vec3 velocityPlaneNormal) {
    /** Checks required value objects. */
    public OrcaAgentConfig {
        if (maximumNeighbours <= 0) throw new IllegalArgumentException("maximumNeighbours must be positive");

        Objects.requireNonNull(shape, "shape");
        Objects.requireNonNull(velocity, "velocity");
        Objects.requireNonNull(velocityPlaneNormal, "velocityPlaneNormal");
    }
    /** Returns the shared default policy.
     * @return native default policy */
    public static OrcaAgentConfig defaults() {
        return new OrcaAgentConfig(
                NavigationShape.sphere(NavigationDefaults.Avoidance.OrcaAgent.RADIUS),
                NavigationDefaults.Avoidance.OrcaAgent.NEIGHBOUR_DISTANCE,
                NavigationDefaults.Avoidance.OrcaAgent.TIME_HORIZON,
                NavigationDefaults.Avoidance.OrcaAgent.MAXIMUM_SPEED,
                Vec3.ZERO,
                NavigationDefaults.Avoidance.OrcaAgent.MAXIMUM_NEIGHBOURS,
                Vec3.ZERO);
    }
    /** Configures an immutable policy without a terminal build call.
     * @param configure field changes
     * @return configured policy
     */
    public static OrcaAgentConfig configured(Consumer<OrcaAgentSetup> configure) {
        var setup = new OrcaAgentSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
