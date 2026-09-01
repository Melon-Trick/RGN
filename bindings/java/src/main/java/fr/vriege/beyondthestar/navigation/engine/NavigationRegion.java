package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Bounds3;
import java.util.Objects;

/** Opaque, generation-safe metadata for a region owned by one navigation engine. */
public final class NavigationRegion {
    private final NavigationEngine owner;
    private final int index;
    private final int generation;
    private final long domain;
    private final Bounds3 bounds;

    NavigationRegion(NavigationEngine owner, int index, int generation, long domain, Bounds3 bounds) {
        this.owner = Objects.requireNonNull(owner, "owner");
        if (generation == 0) {
            throw new IllegalArgumentException("generation must not be zero");
        }
        this.index = index;
        this.generation = generation;
        this.domain = domain;
        this.bounds = Objects.requireNonNull(bounds, "bounds");
    }

    /**
     * Returns the native slot index for diagnostics and serialization.
     *
     * @return native region slot
     */
    public int index() {
        return index;
    }

    /**
     * Returns the generation that protects this handle from stale reuse.
     *
     * @return nonzero handle generation
     */
    public int generation() {
        return generation;
    }

    /**
     * Returns the stable navigation-domain identifier.
     *
     * @return navigation-domain identifier
     */
    public long domain() {
        return domain;
    }

    /**
     * Returns the region's world-space bounds.
     *
     * @return immutable region bounds
     */
    public Bounds3 bounds() {
        return bounds;
    }

    NavigationEngine owner() {
        return owner;
    }
}
