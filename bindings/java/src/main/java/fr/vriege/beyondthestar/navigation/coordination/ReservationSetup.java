package fr.vriege.beyondthestar.navigation.coordination;
/** Fluent native reservation settings. */
public final class ReservationSetup {
    private long maximumAgents;
    private long maximumPoints;
    private double delayStepSeconds;
    private long maximumDelaySteps;

    public ReservationSetup() {
        var defaults = ReservationConfig.defaults();
        maximumAgents = defaults.maximumAgents();
        maximumPoints = defaults.maximumPoints();
        delayStepSeconds = defaults.delayStepSeconds();
        maximumDelaySteps = defaults.maximumDelaySteps();
    }
    /** Sets maximumAgents. @param value value @return this */
    public ReservationSetup maximumAgents(long value) {
        maximumAgents = value;
        return this;
    }
    /** Sets maximumPoints. @param value value @return this */
    public ReservationSetup maximumPoints(long value) {
        maximumPoints = value;
        return this;
    }
    /** Returns validated settings. @return immutable settings */
    public ReservationSetup delayStepSeconds(double value) {
        delayStepSeconds = value;
        return this;
    }

    public ReservationSetup maximumDelaySteps(long value) {
        maximumDelaySteps = value;
        return this;
    }

    public ReservationConfig settings() {
        return new ReservationConfig(maximumAgents, maximumPoints, delayStepSeconds, maximumDelaySteps);
    }
}
