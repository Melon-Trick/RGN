package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.coordination.FormationConfig;
import fr.vriege.beyondthestar.navigation.coordination.FormationSetup;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleSetup;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import java.util.Objects;
import java.util.function.Consumer;

/** Callback-local builder for the native moving formation policy. */
public final class MovingFormationSetup {
    private FormationConfig formation = FormationConfig.defaults();
    private MovingFormationMode mode = MovingFormationMode.fromNative(NavigationDefaults.Motion.MovingFormation.MODE);
    private MotionScheduleConfig schedule = MotionScheduleConfig.defaults();
    private float maximumProbeDistance = NavigationDefaults.Motion.MovingFormation.MAXIMUM_PROBE_DISTANCE,
            probeResolution = NavigationDefaults.Motion.MovingFormation.PROBE_RESOLUTION,
            lookAheadDistance = NavigationDefaults.Motion.MovingFormation.LOOK_AHEAD_DISTANCE;
    private long maximumFrames = NavigationDefaults.Motion.MovingFormation.MAXIMUM_FRAMES,
            maximumChecks = NavigationDefaults.Motion.MovingFormation.MAXIMUM_CHECKS;
    private MovingFormationExecution executionMode =
            MovingFormationExecution.fromNative(NavigationDefaults.Motion.MovingFormation.EXECUTION_MODE);
    private TrajectoryConfig fitting = TrajectoryConfig.defaults();
    private SmoothingConfig smoothing = MovingFormationConfig.defaultSmoothing();
    private long maximumRetimingPasses = NavigationDefaults.Motion.MovingFormation.MAXIMUM_RETIMING_PASSES;
    private float retimingScale = NavigationDefaults.Motion.MovingFormation.RETIMING_SCALE;
    /** Selects the physical execution family.
     * @param value mode
     * @return this builder */
    public MovingFormationSetup execution(MovingFormationExecution value) {
        executionMode = Objects.requireNonNull(value);
        return this;
    }
    /** Configures shared curve fitting.
     * @param value geometric certification
     * @param policy curve and smoothing algorithm
     * @return this builder */
    public MovingFormationSetup curve(TrajectoryConfig value, SmoothingConfig policy) {
        fitting = Objects.requireNonNull(value);
        smoothing = Objects.requireNonNull(policy);
        return this;
    }
    /** Bounds slower retries after a physical refusal.
     * @param passes attempt quota
     * @param scale reduction factor in (0,1)
     * @return this builder */
    public MovingFormationSetup retiming(long passes, float scale) {
        maximumRetimingPasses = passes;
        retimingScale = scale;
        return this;
    }
    /** Creates the default policy. */
    public MovingFormationSetup() {}
    /** Selects the terrain adaptation behavior.
     * @param value mode
     * @return this builder */
    public MovingFormationSetup behavior(MovingFormationMode value) {
        mode = Objects.requireNonNull(value);
        return this;
    }
    /** Configures the shared target layout family.
     * @param configure shared layout policy
     * @return this builder */
    public MovingFormationSetup layout(Consumer<FormationSetup> configure) {
        formation = FormationConfig.configure(configure);
        return this;
    }
    /** Configures physical prediction and reservation timing.
     * @param configure shared timing policy
     * @return this builder */
    public MovingFormationSetup timing(Consumer<MotionScheduleSetup> configure) {
        schedule = MotionScheduleConfig.configure(configure);
        return this;
    }
    /** Bounds lateral terrain measurement.
     * @param distance lateral range
     * @param resolution precision
     * @return this builder */
    public MovingFormationSetup probe(float distance, float resolution) {
        maximumProbeDistance = distance;
        probeResolution = resolution;
        return this;
    }
    /** Sets the distance used to anticipate restrictions.
     * @param value anticipation distance
     * @return this builder */
    public MovingFormationSetup anticipation(float value) {
        lookAheadDistance = value;
        return this;
    }
    /** Bounds the number of guide frames.
     * @param value guide quota
     * @return this builder */
    public MovingFormationSetup frames(long value) {
        maximumFrames = value;
        return this;
    }
    /** Bounds shared terrain and geometry checks.
     * @param value shared work quota
     * @return this builder */
    public MovingFormationSetup checks(long value) {
        maximumChecks = value;
        return this;
    }
    /** Captures and validates the configured policy.
     * @return immutable configuration */
    public MovingFormationConfig settings() {
        return new MovingFormationConfig(
                formation,
                mode,
                schedule,
                maximumProbeDistance,
                probeResolution,
                lookAheadDistance,
                maximumFrames,
                maximumChecks,
                executionMode,
                fitting,
                smoothing,
                maximumRetimingPasses,
                retimingScale);
    }
}
