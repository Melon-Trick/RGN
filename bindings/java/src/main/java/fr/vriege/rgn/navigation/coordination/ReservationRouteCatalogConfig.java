package fr.vriege.rgn.navigation.coordination;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native finite fine-route catalog limits.
 * @param algorithm candidate-generation family
 * Bases are prepared before optional routes. Certified optional point exhaustion is
 * reported by {@link ReservationCatalogResult#preparation()}; CBS qualifies only
 * the supplied finite routes, and other resource/source/control refusals stay failures.
 * @param maximumRoutes upper bound on attempted routes per agent, including the original
 * @param exclusionRadius radius of each captured route patch to avoid
 * @param maximumBytes admitted preparation and remaining CBS search storage; Engine query
 * scratch and retained plans continue to use the Engine ownership budget */
public record ReservationRouteCatalogConfig(
        ReservationRouteAlgorithm algorithm, long maximumRoutes, float exclusionRadius, long maximumBytes) {
    /** Validates native limits. */
    public ReservationRouteCatalogConfig {
        Objects.requireNonNull(algorithm);
        if (maximumRoutes <= 0
                || (algorithm == ReservationRouteAlgorithm.ARRIVAL_SUBREGIONS && maximumRoutes < 2)
                || maximumBytes <= 0
                || !Float.isFinite(exclusionRadius)
                || exclusionRadius <= 0) throw new IllegalArgumentException("invalid route catalog limits");
    }
    /** Returns native defaults.
     * @return immutable defaults */
    public static ReservationRouteCatalogConfig defaults() {
        return new ReservationRouteCatalogConfig(
                ReservationRouteAlgorithm.SPATIAL_EXCLUSION,
                NavigationDefaults.Runtime.ReservationRouteCatalog.MAXIMUM_ROUTES,
                NavigationDefaults.Runtime.ReservationRouteCatalog.EXCLUSION_RADIUS,
                NavigationDefaults.Runtime.ReservationRouteCatalog.MAXIMUM_BYTES);
    }
    /** Applies fluent edits to defaults.
     * @param configure edits
     * @return validated immutable configuration */
    public static ReservationRouteCatalogConfig configure(Consumer<ReservationRouteCatalogSetup> configure) {
        var setup = new ReservationRouteCatalogSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
