package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.runtime.ExecutionControl;

/** Fluent native retained-intent admission policy. */
public final class AvoidanceIntentSetup {
    private long maximumAgents, maximumForecastSteps, maximumPairChecks, maximumBytes, retrySteps;
    private ExecutionControl execution;
    private AvoidanceForecastAlgorithm forecastAlgorithm;

    AvoidanceIntentSetup(AvoidanceIntentConfig value) {
        maximumAgents = value.maximumAgents();
        maximumForecastSteps = value.maximumForecastSteps();
        maximumPairChecks = value.maximumPairChecks();
        maximumBytes = value.maximumBytes();
        retrySteps = value.retrySteps();
        execution = value.execution();
        forecastAlgorithm = value.forecastAlgorithm();
    }
    /** Bounds participant count.
     * @param value positive maximum
     * @return this setup */
    public AvoidanceIntentSetup agents(long value) {
        maximumAgents = value;
        return this;
    }
    /** Bounds shared forecast step count.
     * @param value positive maximum
     * @return this setup */
    public AvoidanceIntentSetup steps(long value) {
        maximumForecastSteps = value;
        return this;
    }
    /** Bounds shared continuous pair comparison count.
     * @param value positive maximum
     * @return this setup */
    public AvoidanceIntentSetup checks(long value) {
        maximumPairChecks = value;
        return this;
    }
    /** Bounds native private payload bytes.
     * @param value positive maximum
     * @return this setup */
    public AvoidanceIntentSetup memory(long value) {
        maximumBytes = value;
        return this;
    }
    /** Paces repeated optional forecast failures without reusing them as collision evidence.
     * @param value number of certified reactive ticks; zero disables pacing
     * @return this setup */
    public AvoidanceIntentSetup retry(long value) {
        retrySteps = value;
        return this;
    }
    /** Sets common execution control.
     * @param value cancellation, deadline and shared ledger
     * @return this setup */
    public AvoidanceIntentSetup control(ExecutionControl value) {
        execution = value;
        return this;
    }

    /** Selects the native terminal forecast strategy.
     * @param value destination rollout or collective stopping
     * @return this setup */
    public AvoidanceIntentSetup forecast(AvoidanceForecastAlgorithm value) {
        forecastAlgorithm = value;
        return this;
    }

    AvoidanceIntentConfig snapshot() {
        return new AvoidanceIntentConfig(
                maximumAgents,
                maximumForecastSteps,
                maximumPairChecks,
                maximumBytes,
                retrySteps,
                execution,
                forecastAlgorithm);
    }
}
