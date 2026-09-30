package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.coordination.FormationConfig;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingCurve;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingOptimizer;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import java.util.Objects;
import java.util.function.Consumer;

/** Configuration for native synchronized physical movement.
 *
 * @param formation existing layout family and separation policy
 *
 * @param mode rigid or measured adaptive behavior
 *
 * @param schedule shared physical time step and group update quota
 *
 * @param maximumProbeDistance lateral measurement range on each side
 *
 * @param probeResolution conservative width precision
 *
 * @param lookAheadDistance anticipation distance along the guide
 *
 * @param maximumFrames guide frame quota
 *
 * @param maximumChecks total geometric work quota
 * @param executionMode continuous fitting or explicit stops
 * @param fitting shared native curve certification policy
 * @param smoothing shared native curve algorithm
 * @param maximumRetimingPasses bounded attempts to satisfy individual dynamics
 * @param retimingScale speed and derivative reduction on each retry */
public record MovingFormationConfig(
        FormationConfig formation,
        MovingFormationMode mode,
        MotionScheduleConfig schedule,
        float maximumProbeDistance,
        float probeResolution,
        float lookAheadDistance,
        long maximumFrames,
        long maximumChecks,
        MovingFormationExecution executionMode,
        TrajectoryConfig fitting,
        SmoothingConfig smoothing,
        long maximumRetimingPasses,
        float retimingScale) {
    /** Preserves the historical stop-at-knots constructor.
     * @param formation layout policy
     * @param mode adaptation mode
     * @param schedule timing policy
     * @param maximumProbeDistance probe range
     * @param probeResolution probe precision
     * @param lookAheadDistance anticipation distance
     * @param maximumFrames frame quota
     * @param maximumChecks work quota */
    public MovingFormationConfig(
            FormationConfig formation,
            MovingFormationMode mode,
            MotionScheduleConfig schedule,
            float maximumProbeDistance,
            float probeResolution,
            float lookAheadDistance,
            long maximumFrames,
            long maximumChecks) {
        this(
                formation,
                mode,
                schedule,
                maximumProbeDistance,
                probeResolution,
                lookAheadDistance,
                maximumFrames,
                maximumChecks,
                MovingFormationExecution.REST_AT_KNOTS,
                TrajectoryConfig.defaults(),
                defaultSmoothing(),
                NavigationDefaults.Motion.MovingFormation.MAXIMUM_RETIMING_PASSES,
                NavigationDefaults.Motion.MovingFormation.RETIMING_SCALE);
    }

    static SmoothingConfig defaultSmoothing() {
        return SmoothingConfig.defaults()
                .withCurve(SmoothingCurve.CUBIC_HERMITE)
                .withOptimizer(SmoothingOptimizer.NONE);
    }

    /** Validates configuration without duplicating native planning. */
    public MovingFormationConfig {
        Objects.requireNonNull(formation);
        Objects.requireNonNull(mode);
        Objects.requireNonNull(schedule);
        Objects.requireNonNull(executionMode);
        Objects.requireNonNull(fitting);
        Objects.requireNonNull(smoothing);
        if (formation.shape() == FormationShape.CUSTOM
                || schedule.braking()
                || !schedule.centerOffset().equals(Vec3.ZERO)
                || schedule.goalHoldSeconds() <= 0
                || !Float.isFinite(maximumProbeDistance)
                || maximumProbeDistance <= 0
                || !Float.isFinite(probeResolution)
                || probeResolution <= 0
                || probeResolution > maximumProbeDistance
                || !Float.isFinite(lookAheadDistance)
                || lookAheadDistance < 0
                || maximumFrames <= 0
                || maximumChecks <= 0
                || maximumRetimingPasses <= 0
                || !Float.isFinite(retimingScale)
                || retimingScale <= 0
                || retimingScale >= 1) throw new IllegalArgumentException("invalid moving formation settings");
    }
    /** Uses the shared native configuration defaults.
     * @return native default policy */
    public static MovingFormationConfig defaults() {
        return new MovingFormationConfig(
                FormationConfig.defaults(),
                MovingFormationMode.fromNative(NavigationDefaults.Motion.MovingFormation.MODE),
                MotionScheduleConfig.defaults(),
                NavigationDefaults.Motion.MovingFormation.MAXIMUM_PROBE_DISTANCE,
                NavigationDefaults.Motion.MovingFormation.PROBE_RESOLUTION,
                NavigationDefaults.Motion.MovingFormation.LOOK_AHEAD_DISTANCE,
                NavigationDefaults.Motion.MovingFormation.MAXIMUM_FRAMES,
                NavigationDefaults.Motion.MovingFormation.MAXIMUM_CHECKS,
                MovingFormationExecution.fromNative(NavigationDefaults.Motion.MovingFormation.EXECUTION_MODE),
                TrajectoryConfig.defaults(),
                defaultSmoothing(),
                NavigationDefaults.Motion.MovingFormation.MAXIMUM_RETIMING_PASSES,
                NavigationDefaults.Motion.MovingFormation.RETIMING_SCALE);
    }
    /** Builds a policy with chained configuration.
     * @param configure fluent setup
     * @return immutable policy */
    public static MovingFormationConfig configure(Consumer<MovingFormationSetup> configure) {
        var setup = new MovingFormationSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
