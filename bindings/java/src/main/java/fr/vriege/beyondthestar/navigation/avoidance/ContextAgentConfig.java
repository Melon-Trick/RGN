package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native ContextAgentConfig policy; semantic validation is performed by the native solver.
 * @param shape native collision shape
 * @param maximumSpeed maximum speed in world units per second
 * @param maximumAcceleration acceleration limit in world units per second squared
 * @param priority positive yielding priority
 * @param externallyControlled whether the host owns integration of this agent
 * @param group application-defined social group identifier
 */
public record ContextAgentConfig(
        NavigationShape shape,
        float maximumSpeed,
        float maximumAcceleration,
        float priority,
        boolean externallyControlled,
        long group) {
    /** Checks required value objects. */
    public ContextAgentConfig {
        Objects.requireNonNull(shape, "shape");
    }
    /** Returns the shared default policy.
     * @return native default policy */
    public static ContextAgentConfig defaults() {
        return new ContextAgentConfig(
                NavigationShape.sphere(NavigationDefaults.Avoidance.ContextAgent.RADIUS),
                NavigationDefaults.Avoidance.ContextAgent.MAXIMUM_SPEED,
                NavigationDefaults.Avoidance.ContextAgent.MAXIMUM_ACCELERATION,
                NavigationDefaults.Avoidance.ContextAgent.PRIORITY,
                false,
                0L);
    }
    /** Configures an immutable policy without a terminal build call.
     * @param configure field changes
     * @return configured policy
     */
    public static ContextAgentConfig configured(Consumer<ContextAgentSetup> configure) {
        var setup = new ContextAgentSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
