package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Fixed-step native controller preview.
 * @param startSeconds absolute simulation start
 * @param braking true to brake instead of following the retained route
 * @param timeStep integration step used during execution too
 * @param maximumSteps bounded number of controller updates
 * @param goalHoldSeconds occupied goal dwell after braking
 * @param centerOffset fixed offset from navigation anchor to reservation sphere */
public record MotionScheduleConfig(
        double startSeconds,
        float timeStep,
        long maximumSteps,
        double goalHoldSeconds,
        Vec3 centerOffset,
        boolean braking) {
    /** Compatible configuration without braking.
     * @param startSeconds absolute start time
     * @param timeStep integration step
     * @param maximumSteps step quota
     * @param goalHoldSeconds stationary occupancy duration
     * @param centerOffset body centre offset */
    public MotionScheduleConfig(
            double startSeconds, float timeStep, long maximumSteps, double goalHoldSeconds, Vec3 centerOffset) {
        this(startSeconds, timeStep, maximumSteps, goalHoldSeconds, centerOffset, false);
    }
    /** Validates preview limits and the fixed body offset. */
    public MotionScheduleConfig {
        Objects.requireNonNull(centerOffset);
        if (!Double.isFinite(startSeconds)
                || startSeconds < 0
                || !Float.isFinite(timeStep)
                || timeStep <= 0
                || maximumSteps <= 0
                || maximumSteps > Integer.MAX_VALUE - 2L
                || !Double.isFinite(goalHoldSeconds)
                || goalHoldSeconds < 0) throw new IllegalArgumentException("invalid motion schedule");
    }
    /** Shared defaults.
     * @return preview configuration */
    public static MotionScheduleConfig defaults() {
        return new MotionScheduleConfig(
                0,
                NavigationDefaults.Runtime.MotionSchedule.TIME_STEP,
                NavigationDefaults.Runtime.MotionSchedule.MAXIMUM_STEPS,
                NavigationDefaults.Runtime.MotionSchedule.GOAL_HOLD_SECONDS,
                Vec3.ZERO,
                NavigationDefaults.Runtime.MotionSchedule.BRAKING);
    }
    /** Applies fluent configuration.
     * @param configure changes
     * @return immutable configuration */
    public static MotionScheduleConfig configure(Consumer<MotionScheduleSetup> configure) {
        var setup = new MotionScheduleSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
