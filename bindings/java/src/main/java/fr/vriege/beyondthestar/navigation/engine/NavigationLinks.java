package fr.vriege.beyondthestar.navigation.engine;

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
}
