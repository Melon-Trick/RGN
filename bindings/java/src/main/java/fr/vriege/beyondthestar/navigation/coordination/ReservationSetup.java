package fr.vriege.beyondthestar.navigation.coordination;
/** Fluent native reservation settings. */
public final class ReservationSetup {
    private long maximumAgents;
    private long maximumPoints;
    private double delayStepSeconds;
    private long maximumDelaySteps;

    /** Starts with the shared native defaults. */
    public ReservationSetup() {
        var defaults = ReservationConfig.defaults();
        maximumAgents = defaults.maximumAgents();
        maximumPoints = defaults.maximumPoints();
        delayStepSeconds = defaults.delayStepSeconds();
        maximumDelaySteps = defaults.maximumDelaySteps();
    }
    /**
     * Sets maximumAgents.
     * @param value value
     * @return this
     */
    public ReservationSetup maximumAgents(long value) {
        maximumAgents = value;
        return this;
    }
    /**
     * Sets maximumPoints.
     * @param value value
     * @return this
     */
    public ReservationSetup maximumPoints(long value) {
        maximumPoints = value;
        return this;
    }
    /**
     * Sets the departure-delay increment in seconds.
     * @param value positive delay increment
     * @return this setup
     */
    public ReservationSetup delayStepSeconds(double value) {
        delayStepSeconds = value;
        return this;
    }

    /** Limits the number of candidate departure delays.
     * @param value bounded candidate count
     * @return this setup
     */
    public ReservationSetup maximumDelaySteps(long value) {
        maximumDelaySteps = value;
        return this;
    }

    /** Returns validated immutable settings.
     * @return configuration snapshot
     */
    public ReservationConfig settings() {
        return new ReservationConfig(maximumAgents, maximumPoints, delayStepSeconds, maximumDelaySteps);
    }
}
