package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Bounded atomic recovery from observed poses, velocities and accelerations.
 * @param algorithm native admission strategy
 * @param cbsSettings native physical CBS limits
 * @param maximumPriorityOrders bounded priority permutations, one preserves input order
 * @param delayDeparture allow bounded departure waits for a group already at rest
 * @param braking true to brake instead of following the retained route
 * @param timeStep fixed integration step shared with execution
 * @param trackingMargin additional admitted tracking radius
 * @param maximumSteps controller updates per moving agent
 * @param goalHoldSeconds occupied goal dwell
 * @param maximumAgents group size limit
 * @param maximumPoints total preview point limit
 */
public record ReservationRecoveryConfig(
        float timeStep,
        float trackingMargin,
        long maximumSteps,
        double goalHoldSeconds,
        long maximumAgents,
        long maximumPoints,
        boolean braking,
        boolean delayDeparture,
        long maximumPriorityOrders,
        ReservationAlgorithm algorithm,
        ReservationCbsConfig cbsSettings) {
    /** Preserves the original priority-search constructor.
     * @param timeStep integration step
     * @param trackingMargin tracking sphere margin
     * @param maximumSteps prediction quota
     * @param goalHoldSeconds goal hold
     * @param maximumAgents agent quota
     * @param maximumPoints point quota
     * @param braking brake mode
     * @param delayDeparture permit departure waits
     * @param maximumPriorityOrders priority permutation quota */
    public ReservationRecoveryConfig(
            float timeStep,
            float trackingMargin,
            long maximumSteps,
            double goalHoldSeconds,
            long maximumAgents,
            long maximumPoints,
            boolean braking,
            boolean delayDeparture,
            long maximumPriorityOrders) {
        this(
                timeStep,
                trackingMargin,
                maximumSteps,
                goalHoldSeconds,
                maximumAgents,
                maximumPoints,
                braking,
                delayDeparture,
                maximumPriorityOrders,
                ReservationAlgorithm.PRIORITY,
                ReservationCbsConfig.defaults());
    }
    /** Compatible configuration preserving input priority.
     * @param timeStep integration step
     * @param trackingMargin additional radius
     * @param maximumSteps preview steps
     * @param goalHoldSeconds goal dwell
     * @param maximumAgents group quota
     * @param maximumPoints preview quota
     * @param braking stop mode
     * @param delayDeparture permit departure waits */
    public ReservationRecoveryConfig(
            float timeStep,
            float trackingMargin,
            long maximumSteps,
            double goalHoldSeconds,
            long maximumAgents,
            long maximumPoints,
            boolean braking,
            boolean delayDeparture) {
        this(
                timeStep,
                trackingMargin,
                maximumSteps,
                goalHoldSeconds,
                maximumAgents,
                maximumPoints,
                braking,
                delayDeparture,
                NavigationDefaults.Runtime.ReservationRecovery.MAXIMUM_PRIORITY_ORDERS);
    }
    /** Compatible configuration without braking.
     * @param timeStep integration step
     * @param trackingMargin additional sphere radius
     * @param maximumSteps per-agent step quota
     * @param goalHoldSeconds stationary occupancy duration
     * @param maximumAgents group quota
     * @param maximumPoints total point quota */
    public ReservationRecoveryConfig(
            float timeStep,
            float trackingMargin,
            long maximumSteps,
            double goalHoldSeconds,
            long maximumAgents,
            long maximumPoints) {
        this(timeStep, trackingMargin, maximumSteps, goalHoldSeconds, maximumAgents, maximumPoints, false, false);
    }
    /** Compatible configuration without departure rescheduling.
     * @param timeStep integration step
     * @param trackingMargin additional sphere radius
     * @param maximumSteps per-agent step quota
     * @param goalHoldSeconds stationary occupancy duration
     * @param maximumAgents group quota
     * @param maximumPoints total point quota
     * @param braking bounded stop mode */
    public ReservationRecoveryConfig(
            float timeStep,
            float trackingMargin,
            long maximumSteps,
            double goalHoldSeconds,
            long maximumAgents,
            long maximumPoints,
            boolean braking) {
        this(timeStep, trackingMargin, maximumSteps, goalHoldSeconds, maximumAgents, maximumPoints, braking, false);
    }
    /** Validates limits before allocating or mutating a native schedule. */
    public ReservationRecoveryConfig {
        Objects.requireNonNull(algorithm);
        Objects.requireNonNull(cbsSettings);
        if (!Float.isFinite(timeStep)
                || timeStep <= 0
                || !Float.isFinite(trackingMargin)
                || trackingMargin < 0
                || maximumSteps <= 0
                || maximumSteps > Integer.MAX_VALUE - 2L
                || !Double.isFinite(goalHoldSeconds)
                || goalHoldSeconds <= 0
                || maximumAgents <= 0
                || maximumAgents > Integer.MAX_VALUE
                || maximumPoints < 2
                || maximumPoints > Integer.MAX_VALUE
                || maximumPriorityOrders <= 0)
            throw new IllegalArgumentException("invalid reservation recovery limits");
    }
    /** Shared native defaults.
     * @return recovery limits */
    public static ReservationRecoveryConfig defaults() {
        return new ReservationRecoveryConfig(
                NavigationDefaults.Runtime.MotionSchedule.TIME_STEP,
                NavigationDefaults.Runtime.ReservationRecovery.TRACKING_MARGIN,
                NavigationDefaults.Runtime.MotionSchedule.MAXIMUM_STEPS,
                NavigationDefaults.Runtime.MotionSchedule.GOAL_HOLD_SECONDS,
                NavigationDefaults.Runtime.ReservationRecovery.MAXIMUM_AGENTS,
                NavigationDefaults.Runtime.ReservationRecovery.MAXIMUM_POINTS,
                NavigationDefaults.Runtime.MotionSchedule.BRAKING,
                NavigationDefaults.Runtime.ReservationRecovery.DELAY_DEPARTURE);
    }
    /** Applies fluent configuration.
     * @param configure changes
     * @return validated limits */
    public static ReservationRecoveryConfig configure(Consumer<ReservationRecoverySetup> configure) {
        var setup = new ReservationRecoverySetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
