package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import java.util.Objects;

/** Engine-owned link facade: automatic links need no calls; exceptional links use a builder. */
public final class NavigationLinks {
    private final NavigationEngine engine;

    NavigationLinks(NavigationEngine engine) {
        this.engine = Objects.requireNonNull(engine, "engine");
    }

    /**
     * Starts an exceptional/manual connection between two engine regions.
     *
     * @param from source region
     * @param to destination region
     * @return fluent connection builder
     */
    public NavigationLinkBuilder between(NavigationRegion from, NavigationRegion to) {
        return new NavigationLinkBuilder(this, from, to);
    }

    /**
     * Adds a complete immutable link descriptor.
     *
     * @param link descriptor to add
     * @return nonzero native transition identifier
     */
    public long add(NavigationLink link) {
        return engine.connect(Objects.requireNonNull(link, "link"));
    }

    /** Validates and publishes a guided descriptor using host collision and native certification.
     * @param link guided link descriptor
     * @param collision borrowed whole-segment collision oracle
     * @param radius spherical agent clearance
     * @return nonzero committed transition identifier
     */
    public long addGuided(NavigationLink link, TrajectoryConstraint collision, float radius) {
        return engine.connectGuided(link, collision, radius);
    }
}
