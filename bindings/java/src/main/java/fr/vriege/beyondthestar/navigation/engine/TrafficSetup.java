package fr.vriege.beyondthestar.navigation.engine;
/** Fluent opt-in traffic arbitration configuration. */
public final class TrafficSetup {
    private boolean enabled;
    private double intervalSeconds;
    private double cooldownSeconds;
    private double minimumGainSeconds;
    private double minimumGainRatio;
    private float forecastTimeStep;
    private long maximumForecastSteps;
    /** Starts from the shared native defaults. */
    public TrafficSetup() {
        var defaults = TrafficConfig.defaults();
        enabled = defaults.enabled();
        intervalSeconds = defaults.intervalSeconds();
        cooldownSeconds = defaults.cooldownSeconds();
        minimumGainSeconds = defaults.minimumGainSeconds();
        minimumGainRatio = defaults.minimumGainRatio();
        forecastTimeStep = defaults.forecastTimeStep();
        maximumForecastSteps = defaults.maximumForecastSteps();
    }
    /** Sets enabled.
     * @param value setting
     * @return this setup */
    public TrafficSetup enabled(boolean value) {
        enabled = value;
        return this;
    }
    /** Sets intervalSeconds.
     * @param value setting
     * @return this setup */
    public TrafficSetup intervalSeconds(double value) {
        intervalSeconds = value;
        return this;
    }
    /** Sets cooldownSeconds.
     * @param value setting
     * @return this setup */
    public TrafficSetup cooldownSeconds(double value) {
        cooldownSeconds = value;
        return this;
    }
    /** Sets minimumGainSeconds.
     * @param value setting
     * @return this setup */
    public TrafficSetup minimumGainSeconds(double value) {
        minimumGainSeconds = value;
        return this;
    }
    /** Sets minimumGainRatio.
     * @param value setting
     * @return this setup */
    public TrafficSetup minimumGainRatio(double value) {
        minimumGainRatio = value;
        return this;
    }
    /** Sets forecastTimeStep.
     * @param value setting
     * @return this setup */
    public TrafficSetup forecastTimeStep(float value) {
        forecastTimeStep = value;
        return this;
    }
    /** Sets maximumForecastSteps.
     * @param value setting
     * @return this setup */
    public TrafficSetup maximumForecastSteps(long value) {
        maximumForecastSteps = value;
        return this;
    }
    /** Captures validated settings.
     * @return immutable values */
    public TrafficConfig settings() {
        return new TrafficConfig(
                enabled,
                intervalSeconds,
                cooldownSeconds,
                minimumGainSeconds,
                minimumGainRatio,
                forecastTimeStep,
                maximumForecastSteps);
    }
}
