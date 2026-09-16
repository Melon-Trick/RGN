package fr.vriege.beyondthestar.navigation.avoidance;

/** Mutable callback configuration for {@link ContextConfig}. */
public final class ContextSetup {
    private float timeStep;
    private float predictionTime;
    private float wallPadding;
    private float pathWeight;
    private float velocityContinuityWeight;
    private float stuckSpeedThreshold;
    private float stuckDuration;
    private float recoveryDuration;
    private long maximumNeighbours;
    private PairParameters defaultPair;

    ContextSetup(ContextConfig initial) {
        timeStep = initial.timeStep();
        predictionTime = initial.predictionTime();
        wallPadding = initial.wallPadding();
        pathWeight = initial.pathWeight();
        velocityContinuityWeight = initial.velocityContinuityWeight();
        stuckSpeedThreshold = initial.stuckSpeedThreshold();
        stuckDuration = initial.stuckDuration();
        recoveryDuration = initial.recoveryDuration();
        maximumNeighbours = initial.maximumNeighbours();
        defaultPair = initial.defaultPair();
    }
    /** Sets simulation step in seconds, positive.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup timeStep(float value) {
        timeStep = value;
        return this;
    }
    /** Sets context prediction horizon in seconds.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup predictionTime(float value) {
        predictionTime = value;
        return this;
    }
    /** Sets extra wall clearance in world units.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup wallPadding(float value) {
        wallPadding = value;
        return this;
    }
    /** Sets weight of preferred velocity.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup pathWeight(float value) {
        pathWeight = value;
        return this;
    }
    /** Sets weight of velocity continuity.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup velocityContinuityWeight(float value) {
        velocityContinuityWeight = value;
        return this;
    }
    /** Sets speed below which progress is considered stalled.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup stuckSpeedThreshold(float value) {
        stuckSpeedThreshold = value;
        return this;
    }
    /** Sets seconds before entering recovery.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup stuckDuration(float value) {
        stuckDuration = value;
        return this;
    }
    /** Sets duration of recovery in seconds.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup recoveryDuration(float value) {
        recoveryDuration = value;
        return this;
    }
    /** Sets positive bound on considered neighbours.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup maximumNeighbours(long value) {
        maximumNeighbours = value;
        return this;
    }
    /** Sets default pairwise social policy.
     * @param value new value
     * @return this configuration
     */
    public ContextSetup defaultPair(PairParameters value) {
        defaultPair = value;
        return this;
    }

    ContextConfig snapshot() {
        return new ContextConfig(
                timeStep,
                predictionTime,
                wallPadding,
                pathWeight,
                velocityContinuityWeight,
                stuckSpeedThreshold,
                stuckDuration,
                recoveryDuration,
                maximumNeighbours,
                defaultPair);
    }
}
