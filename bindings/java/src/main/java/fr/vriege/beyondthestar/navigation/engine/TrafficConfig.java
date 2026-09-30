package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Automatic native route arbitration. Scores combine physical duration and traffic cost/speed.
 * @param enabled native enabled
 * @param intervalSeconds native intervalSeconds
 * @param cooldownSeconds native cooldownSeconds
 * @param minimumGainSeconds native minimumGainSeconds
 * @param minimumGainRatio native minimumGainRatio
 * @param forecastTimeStep native forecastTimeStep
 * @param maximumForecastSteps native maximumForecastSteps
 */
public record TrafficConfig(
        boolean enabled,
        double intervalSeconds,
        double cooldownSeconds,
        double minimumGainSeconds,
        double minimumGainRatio,
        float forecastTimeStep,
        long maximumForecastSteps) {
    /** Validates finite gains, intervals and bounded prediction. */
    public TrafficConfig {
        if (!Double.isFinite(intervalSeconds)
                || intervalSeconds <= 0
                || !Double.isFinite(cooldownSeconds)
                || cooldownSeconds < 0
                || !Double.isFinite(minimumGainSeconds)
                || minimumGainSeconds < 0
                || !Double.isFinite(minimumGainRatio)
                || minimumGainRatio < 0
                || minimumGainRatio > 1
                || !Float.isFinite(forecastTimeStep)
                || forecastTimeStep <= 0
                || maximumForecastSteps <= 0
                || maximumForecastSteps > Long.MAX_VALUE - 2)
            throw new IllegalArgumentException("invalid traffic settings");
    }
    /** Shared defaults; automatic arbitration is disabled.
     * @return configuration */
    public static TrafficConfig defaults() {
        return new TrafficConfig(
                NavigationDefaults.Runtime.Traffic.ENABLED,
                NavigationDefaults.Runtime.Traffic.INTERVAL_SECONDS,
                NavigationDefaults.Runtime.Traffic.COOLDOWN_SECONDS,
                NavigationDefaults.Runtime.Traffic.MINIMUM_GAIN_SECONDS,
                NavigationDefaults.Runtime.Traffic.MINIMUM_GAIN_RATIO,
                NavigationDefaults.Runtime.Traffic.FORECAST_TIME_STEP,
                NavigationDefaults.Runtime.Traffic.MAXIMUM_FORECAST_STEPS);
    }
    /** Configure without a terminal build call.
     * @param configure fluent configuration
     * @return immutable values */
    public static TrafficConfig configure(Consumer<TrafficSetup> configure) {
        var setup = new TrafficSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
