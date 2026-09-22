package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Immutable native formation input.
 * @param id id
 * @param position position
 * @param radius radius
 * @param maximumSpeed maximumSpeed
 * @param previousSlot previousSlot
 */
public record FormationAgent(long id, Vec3 position, float radius, float maximumSpeed, long previousSlot) {
    /** Validates and retains the supplied record components. */
    public FormationAgent {
        Objects.requireNonNull(position);
        if (id == 0 || !Float.isFinite(radius) || radius < 0 || !Float.isFinite(maximumSpeed) || maximumSpeed <= 0)
            throw new IllegalArgumentException("invalid formation agent");
    }
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure fluent input
     * @return immutable input
     */
    public static FormationAgent configure(Consumer<FormationAgentSetup> configure) {
        var setup = new FormationAgentSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
