package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Bounded native LPA* settings.
 * @param maximumNodes snapshot node cap
 * @param maximumPortals snapshot directed portal cap
 * @param maximumExpansions expansions per repair call */
public record IncrementalConfig(long maximumNodes, long maximumPortals, long maximumExpansions) {
    /** Validates and retains the supplied record components. */
    public IncrementalConfig {
        if (maximumNodes <= 0 || maximumPortals <= 0 || maximumExpansions <= 0)
            throw new IllegalArgumentException("positive incremental limits required");
    }
    /**
     * Returns the defaults generated from the shared native configuration schema.
     *
     * @return shared defaults
     */
    public static IncrementalConfig defaults() {
        return new IncrementalConfig(
                NavigationDefaults.Pathfinding.Incremental.MAXIMUM_NODES,
                NavigationDefaults.Pathfinding.Incremental.MAXIMUM_PORTALS,
                NavigationDefaults.Pathfinding.Incremental.MAXIMUM_EXPANSIONS);
    }
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure fluent settings
     * @return immutable settings
     */
    public static IncrementalConfig configure(Consumer<IncrementalSetup> configure) {
        var setup = new IncrementalSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
