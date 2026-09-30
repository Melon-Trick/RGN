package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Fluent settings for atomic physical schedule recovery. */
public final class ReservationRecoverySetup {
    /** Creates shared defaults. */
    public ReservationRecoverySetup() {}

    private ReservationAlgorithm algorithm = ReservationAlgorithm.PRIORITY;
    private ReservationCbsConfig cbsSettings = ReservationCbsConfig.defaults();
    /** Selects native admission.
     * @param value supported strategy
     * @return this setup */
    public ReservationRecoverySetup strategy(ReservationAlgorithm value) {
        algorithm = Objects.requireNonNull(value);
        return this;
    }
    /** Selects CBS with explicit limits.
     * @param value CBS limits
     * @return this setup */
    public ReservationRecoverySetup cbs(ReservationCbsConfig value) {
        cbsSettings = Objects.requireNonNull(value);
        algorithm = ReservationAlgorithm.CBS;
        return this;
    }
    /** Selects CBS with fluent limits.
     * @param configure CBS limits
     * @return this setup */
    public ReservationRecoverySetup cbs(Consumer<ReservationCbsSetup> configure) {
        return cbs(ReservationCbsConfig.configure(configure));
    }
    /** Selects CBS with defaults.
     * @return this setup */
    public ReservationRecoverySetup cbs() {
        return cbs(ReservationCbsConfig.defaults());
    }
    /** Selects bounded priority permutations.
     * @return this setup */
    public ReservationRecoverySetup priority() {
        algorithm = ReservationAlgorithm.PRIORITY;
        return this;
    }

    private long maximumPriorityOrders = NavigationDefaults.Runtime.ReservationRecovery.MAXIMUM_PRIORITY_ORDERS;
    /** Bounds priority permutations for fixed routes.
     * @param value maximum number of orders, including input order
     * @return this setup */
    public ReservationRecoverySetup orders(long value) {
        maximumPriorityOrders = value;
        return this;
    }

    private boolean delayDeparture = NavigationDefaults.Runtime.ReservationRecovery.DELAY_DEPARTURE;
    private boolean braking = NavigationDefaults.Runtime.MotionSchedule.BRAKING;
    private float timeStep = NavigationDefaults.Runtime.MotionSchedule.TIME_STEP;
    private float trackingMargin = NavigationDefaults.Runtime.ReservationRecovery.TRACKING_MARGIN;
    private long maximumSteps = NavigationDefaults.Runtime.MotionSchedule.MAXIMUM_STEPS;
    private double goalHoldSeconds = NavigationDefaults.Runtime.MotionSchedule.GOAL_HOLD_SECONDS;
    private long maximumAgents = NavigationDefaults.Runtime.ReservationRecovery.MAXIMUM_AGENTS;
    private long maximumPoints = NavigationDefaults.Runtime.ReservationRecovery.MAXIMUM_POINTS;
    /** Sets fixed integration step shared with execution.
     * @param value new value
     * @return this setup */
    public ReservationRecoverySetup step(float value) {
        timeStep = value;
        return this;
    }
    /** Sets additional admitted tracking radius.
     * @param value new value
     * @return this setup */
    public ReservationRecoverySetup margin(float value) {
        trackingMargin = value;
        return this;
    }
    /** Sets controller updates per moving agent.
     * @param value new value
     * @return this setup */
    public ReservationRecoverySetup steps(long value) {
        maximumSteps = value;
        return this;
    }
    /** Sets occupied goal dwell.
     * @param value new value
     * @return this setup */
    public ReservationRecoverySetup hold(double value) {
        goalHoldSeconds = value;
        return this;
    }
    /** Sets group size limit.
     * @param value new value
     * @return this setup */
    public ReservationRecoverySetup agents(long value) {
        maximumAgents = value;
        return this;
    }
    /** Sets total preview point limit.
     * @param value new value
     * @return this setup */
    public ReservationRecoverySetup points(long value) {
        maximumPoints = value;
        return this;
    }
    /** Validated settings.
     * @return immutable configuration */
    public ReservationRecoveryConfig settings() {
        return new ReservationRecoveryConfig(
                timeStep,
                trackingMargin,
                maximumSteps,
                goalHoldSeconds,
                maximumAgents,
                maximumPoints,
                braking,
                delayDeparture,
                maximumPriorityOrders,
                algorithm,
                cbsSettings);
    }
    /** Permits bounded fixed-step departure waits for bodies already at rest.
     * @param value enable temporal scheduling
     * @return this setup */
    public ReservationRecoverySetup delay(boolean value) {
        delayDeparture = value;
        return this;
    }
    /** Selects bounded braking instead of route following.
     * @param value true to stop, false to resume
     * @return this setup */
    public ReservationRecoverySetup brake(boolean value) {
        braking = value;
        return this;
    }
}
