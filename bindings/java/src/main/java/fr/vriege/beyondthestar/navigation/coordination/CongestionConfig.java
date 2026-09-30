package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native congestion settings.
 * @param maximumObservations maximumObservations
 * @param halfLifeSeconds halfLifeSeconds
 * @param expirySeconds expirySeconds
 * @param blendFactor blendFactor
 * @param deadband deadband
 * @param maximumPenalty maximumPenalty
 * @param scope provider or host world identity
 */
public record CongestionConfig(
        long maximumObservations,
        double halfLifeSeconds,
        double expirySeconds,
        float blendFactor,
        float deadband,
        float maximumPenalty,
        CongestionScope scope) {
    /** Validates and retains the supplied record components. */
    public CongestionConfig {
        Objects.requireNonNull(scope);
        if (maximumObservations <= 0
                || !Double.isFinite(halfLifeSeconds)
                || halfLifeSeconds <= 0
                || !Double.isFinite(expirySeconds)
                || expirySeconds <= 0
                || !Float.isFinite(blendFactor)
                || blendFactor <= 0
                || blendFactor > 1
                || !Float.isFinite(deadband)
                || deadband < 0
                || !Float.isFinite(maximumPenalty)
                || maximumPenalty < 0) throw new IllegalArgumentException("invalid congestion settings");
    }
    /**
     * Shared native defaults.
     * @return defaults
     */
    public static CongestionConfig defaults() {
        return new CongestionConfig(
                NavigationDefaults.Pathfinding.Congestion.MAXIMUM_OBSERVATIONS,
                NavigationDefaults.Pathfinding.Congestion.HALF_LIFE_SECONDS,
                NavigationDefaults.Pathfinding.Congestion.EXPIRY_SECONDS,
                NavigationDefaults.Pathfinding.Congestion.BLEND_FACTOR,
                NavigationDefaults.Pathfinding.Congestion.DEADBAND,
                NavigationDefaults.Pathfinding.Congestion.MAXIMUM_PENALTY,
                CongestionScope.values()[NavigationDefaults.Pathfinding.Congestion.SCOPE]);
    }
    /**
     * Applies fluent configuration.
     * @param configure callback
     * @return settings
     */
    public static CongestionConfig configure(Consumer<CongestionSetup> configure) {
        var setup = new CongestionSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
