package fr.vriege.beyondthestar.navigation.coordination;

/** Fluent native fine-route candidate limits. */
public final class ReservationRouteCatalogSetup {
    private final ReservationRouteCatalogConfig defaults = ReservationRouteCatalogConfig.defaults();
    private ReservationRouteAlgorithm algorithm = defaults.algorithm();
    private long maximumRoutes = defaults.maximumRoutes();
    private float exclusionRadius = defaults.exclusionRadius();
    private long maximumBytes = defaults.maximumBytes();
    /** Starts with native defaults. */
    public ReservationRouteCatalogSetup() {}
    /** Selects candidate generation.
     * @param value native family
     * @return this setup */
    public ReservationRouteCatalogSetup strategy(ReservationRouteAlgorithm value) {
        algorithm = value;
        return this;
    }
    /** Bounds queries per agent.
     * @param value positive limit
     * @return this setup */
    public ReservationRouteCatalogSetup routes(long value) {
        maximumRoutes = value;
        return this;
    }
    /** Sets spatial patch radius.
     * @param value positive finite radius
     * @return this setup */
    public ReservationRouteCatalogSetup radius(float value) {
        exclusionRadius = value;
        return this;
    }
    /** Bounds admitted catalog storage.
     * @param value positive byte limit
     * @return this setup */
    public ReservationRouteCatalogSetup bytes(long value) {
        maximumBytes = value;
        return this;
    }
    /** Builds immutable configuration.
     * @return validated settings */
    public ReservationRouteCatalogConfig settings() {
        return new ReservationRouteCatalogConfig(algorithm, maximumRoutes, exclusionRadius, maximumBytes);
    }
}
