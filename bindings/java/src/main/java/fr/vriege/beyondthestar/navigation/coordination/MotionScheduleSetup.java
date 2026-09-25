package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Fluent settings for the native controller's physical reservation preview. */
public final class MotionScheduleSetup {
    private double startSeconds;
    private float timeStep;
    private long maximumSteps;
    private double goalHoldSeconds;
    private Vec3 centerOffset;
    private boolean braking;
    /** Starts with the shared SDK defaults. */
    public MotionScheduleSetup() {
        var defaults = MotionScheduleConfig.defaults();
        startSeconds = defaults.startSeconds();
        timeStep = defaults.timeStep();
        maximumSteps = defaults.maximumSteps();
        goalHoldSeconds = defaults.goalHoldSeconds();
        centerOffset = defaults.centerOffset();
        braking = defaults.braking();
    }
    /** Absolute start.
     * @param value seconds
     * @return this */
    public MotionScheduleSetup start(double value) {
        startSeconds = value;
        return this;
    }
    /** Fixed integration step.
     * @param value seconds
     * @return this */
    public MotionScheduleSetup step(float value) {
        timeStep = value;
        return this;
    }
    /** Controller work limit.
     * @param value steps
     * @return this */
    public MotionScheduleSetup steps(long value) {
        maximumSteps = value;
        return this;
    }
    /** Occupied goal dwell; zero omits it for explicit composition with the next segment.
     * @param value seconds
     * @return this */
    public MotionScheduleSetup hold(double value) {
        goalHoldSeconds = value;
        return this;
    }
    /** Sphere centre offset.
     * @param value offset
     * @return this */
    public MotionScheduleSetup offset(Vec3 value) {
        centerOffset = value;
        return this;
    }
    /** Materializes immutable validated values.
     * @return settings */
    public MotionScheduleConfig settings() {
        return new MotionScheduleConfig(startSeconds, timeStep, maximumSteps, goalHoldSeconds, centerOffset, braking);
    }
    /** Selects bounded braking instead of route following.
     * @param value true to stop, false to resume
     * @return this setup */
    public MotionScheduleSetup brake(boolean value) {
        braking = value;
        return this;
    }
}
