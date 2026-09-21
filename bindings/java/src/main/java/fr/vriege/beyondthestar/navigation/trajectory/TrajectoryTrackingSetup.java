package fr.vriege.beyondthestar.navigation.trajectory;
/** Callback-local native tracker configuration. */
public final class TrajectoryTrackingSetup {
    private float maximumDeviation;
    private float targetMovementThreshold;
    private float projectionSpacing;
    private long maximumProjectionSamples;
    /** Initializes native defaults. */
    public TrajectoryTrackingSetup() {
        var defaults = TrajectoryTrackingConfig.defaults();
        maximumDeviation = defaults.maximumDeviation();
        targetMovementThreshold = defaults.targetMovementThreshold();
        projectionSpacing = defaults.projectionSpacing();
        maximumProjectionSamples = defaults.maximumProjectionSamples();
    }
    /** Sets maximumDeviation.
     *
     * @param value native parameter
     *
     * @return this setup */
    public TrajectoryTrackingSetup maximumDeviation(float value) {
        maximumDeviation = value;
        return this;
    }
    /** Sets targetMovementThreshold.
     *
     * @param value native parameter
     *
     * @return this setup */
    public TrajectoryTrackingSetup targetMovementThreshold(float value) {
        targetMovementThreshold = value;
        return this;
    }
    /** Sets projectionSpacing.
     *
     * @param value native parameter
     *
     * @return this setup */
    public TrajectoryTrackingSetup projectionSpacing(float value) {
        projectionSpacing = value;
        return this;
    }
    /** Sets maximumProjectionSamples.
     *
     * @param value native parameter
     *
     * @return this setup */
    public TrajectoryTrackingSetup maximumProjectionSamples(long value) {
        maximumProjectionSamples = value;
        return this;
    }
    /** Captures settings.
     * @return immutable configuration */
    public TrajectoryTrackingConfig settings() {
        return new TrajectoryTrackingConfig(
                maximumDeviation, targetMovementThreshold, projectionSpacing, maximumProjectionSamples);
    }
}
