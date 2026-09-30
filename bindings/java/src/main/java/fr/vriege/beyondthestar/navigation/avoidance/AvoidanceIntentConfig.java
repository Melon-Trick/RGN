package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import java.util.Objects;
import java.util.function.Consumer;

/** Shared bounds for native forecast capture, terminal rollout, pair checks and retained cache.
 * Reactive preparation keeps its own solver budgets. Shared immutable source plans/support,
 * Java transport storage and allocator bookkeeping are excluded from maximumBytes.
 * @param maximumAgents maximum covered solver participants
 * @param maximumForecastSteps shared physical step budget across every participant
 * @param maximumPairChecks shared continuous occupancy comparison budget
 * @param maximumBytes native private forecast/cache payload budget
 * @param retrySteps certified reactive ticks between optional failed forecasts; zero disables pacing
 * @param execution shared cancellation, deadline and memory ledger
 * @param forecastAlgorithm terminal forecast strategy */
public record AvoidanceIntentConfig(
        long maximumAgents,
        long maximumForecastSteps,
        long maximumPairChecks,
        long maximumBytes,
        long retrySteps,
        ExecutionControl execution,
        AvoidanceForecastAlgorithm forecastAlgorithm) {
    /** Validates bounded native work. */
    public AvoidanceIntentConfig {
        Objects.requireNonNull(execution);
        Objects.requireNonNull(forecastAlgorithm);
        if (maximumAgents <= 0
                || maximumForecastSteps <= 0
                || maximumPairChecks <= 0
                || maximumBytes <= 0
                || retrySteps < 0) throw new IllegalArgumentException("invalid intent admission budget");
    }
    /** Preserves the destination forecast policy of earlier callers.
     * @param maximumAgents participant bound
     * @param maximumForecastSteps shared step bound
     * @param maximumPairChecks shared pair bound
     * @param maximumBytes private memory bound
     * @param retrySteps reactive retry spacing
     * @param execution execution control */
    public AvoidanceIntentConfig(
            long maximumAgents,
            long maximumForecastSteps,
            long maximumPairChecks,
            long maximumBytes,
            long retrySteps,
            ExecutionControl execution) {
        this(
                maximumAgents,
                maximumForecastSteps,
                maximumPairChecks,
                maximumBytes,
                retrySteps,
                execution,
                AvoidanceForecastAlgorithm.DESTINATION);
    }
    /** Returns shared native defaults.
     * @return default complete policy */
    public static AvoidanceIntentConfig defaults() {
        return new AvoidanceIntentConfig(
                NavigationDefaults.Avoidance.Intent.MAXIMUM_AGENTS,
                NavigationDefaults.Avoidance.Intent.MAXIMUM_FORECAST_STEPS,
                NavigationDefaults.Avoidance.Intent.MAXIMUM_PAIR_CHECKS,
                NavigationDefaults.Avoidance.Intent.MAXIMUM_BYTES,
                NavigationDefaults.Avoidance.Intent.RETRY_STEPS,
                ExecutionControl.defaults());
    }
    /** Configures native admission through a fluent setup.
     * @param configure requested changes
     * @return complete immutable policy */
    public static AvoidanceIntentConfig configured(Consumer<AvoidanceIntentSetup> configure) {
        var setup = new AvoidanceIntentSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
