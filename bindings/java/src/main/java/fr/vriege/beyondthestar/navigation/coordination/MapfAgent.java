package fr.vriege.beyondthestar.navigation.coordination;

import java.util.Objects;
import java.util.function.Consumer;

/** Agent on a captured coarse graph. The radius is a conservative body sphere.
 *
 * @param id nonzero owner
 * @param start source node
 * @param goal destination node
 *
 * @param radius body radius
 * @param maximumSpeed maximum linear speed */
public record MapfAgent(long id, long start, long goal, float radius, float maximumSpeed) {
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure agent identity, endpoints and body
     * @return immutable agent
     */
    public static MapfAgent configure(Consumer<MapfAgentSetup> configure) {
        var setup = new MapfAgentSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }

    /** Validates and retains the supplied record components. */
    public MapfAgent {
        if (id == 0
                || start == 0
                || goal == 0
                || !Float.isFinite(radius)
                || radius < 0
                || !Float.isFinite(maximumSpeed)
                || maximumSpeed <= 0) throw new IllegalArgumentException("invalid MAPF agent");
    }
}
