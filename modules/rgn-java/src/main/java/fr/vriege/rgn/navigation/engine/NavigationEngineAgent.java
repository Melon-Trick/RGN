package fr.vriege.rgn.navigation.engine;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.engine.NativeEngineHandleCodec;
import fr.vriege.rgn.navigation.coordination.MotionSchedule;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.MotionScheduleSetup;
import fr.vriege.rgn.navigation.coordination.ReservationConflict;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.models.DrivenConfig;
import fr.vriege.rgn.navigation.models.DrivenSchedule;
import fr.vriege.rgn.navigation.models.DrivenSetup;
import fr.vriege.rgn.navigation.models.DrivenState;
import fr.vriege.rgn.navigation.models.DrivenStepResult;
import fr.vriege.rgn.navigation.models.MotionModel;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.query.NavigationPath;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.trajectory.MotionPlan;
import fr.vriege.rgn.navigation.world.DomainRoutes;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.navigation.world.IncrementalSetup;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.function.Consumer;

/** Stale-safe agent owned by one {@link NavigationEngine}. */
public final class NavigationEngineAgent implements AutoCloseable {
    /** Same Engine step with facts from its final applicable proposal.
     * A masked raw body has no receipt. This grants no physical authority.
     * @param model pure retained model
     * @param observed complete actual state
     * @param deltaTime simulation step
     * @param config physical settings
     * @return lifecycle/body result and optional native producer facts */
    public DrivenStepResult<NavigationDrivenFrame> driveWithReceipt(
            MotionModel model, DrivenState observed, float deltaTime, DrivenConfig config) {
        requireOpen();
        return engine.driveWithReceipt(
                index,
                generation,
                Objects.requireNonNull(model),
                Objects.requireNonNull(observed),
                deltaTime,
                Objects.requireNonNull(config));
    }

    /** Fluent form of the same single Engine call.
     * @param model pure retained model
     * @param observed complete actual state
     * @param deltaTime simulation step
     * @param configure physical settings
     * @return lifecycle/body and optional facts */
    public DrivenStepResult<NavigationDrivenFrame> driveWithReceipt(
            MotionModel model, DrivenState observed, float deltaTime, Consumer<DrivenSetup> configure) {
        return driveWithReceipt(model, observed, deltaTime, DrivenConfig.configure(configure));
    }

    /** Updates this agent using the shared physical controller and normal Engine lifecycle.
     * @param model pure retained model
     * @param observed complete actual state
     * @param deltaTime fixed simulation step
     * @param config actuator, environment and parking settings
     * @return lifecycle and physical proposal */
    public NavigationDrivenFrame drive(MotionModel model, DrivenState observed, float deltaTime, DrivenConfig config) {
        requireOpen();
        return engine.drive(
                index,
                generation,
                Objects.requireNonNull(model),
                Objects.requireNonNull(observed),
                deltaTime,
                Objects.requireNonNull(config));
    }
    /** Updates with a fluent physical configuration.
     * @param model pure retained model
     * @param observed complete actual state
     * @param deltaTime fixed simulation step
     * @param configure actuator, environment and parking configuration
     * @return lifecycle and physical proposal */
    public NavigationDrivenFrame drive(
            MotionModel model, DrivenState observed, float deltaTime, Consumer<DrivenSetup> configure) {
        return drive(model, observed, deltaTime, DrivenConfig.configure(configure));
    }
    /** Previews the same physical execution without advancing this agent.
     * @param model pure retained model
     * @param observed complete actual state
     * @param config physical settings
     * @param schedule timing and quota settings
     * @return bounded complete physical schedule */
    public DrivenSchedule drivenSchedule(
            MotionModel model, DrivenState observed, DrivenConfig config, MotionScheduleConfig schedule) {
        requireOpen();
        return engine.drivenSchedule(
                index,
                generation,
                Objects.requireNonNull(model),
                Objects.requireNonNull(observed),
                Objects.requireNonNull(config),
                Objects.requireNonNull(schedule));
    }
    /** Previews physical motion with fluent configuration.
     * @param model pure retained model
     * @param observed actual state
     * @param configure physical configuration
     * @param schedule timing configuration
     * @return complete preview */
    public DrivenSchedule drivenSchedule(
            MotionModel model, DrivenState observed, Consumer<DrivenSetup> configure, MotionScheduleConfig schedule) {
        return drivenSchedule(model, observed, DrivenConfig.configure(configure), schedule);
    }

    /** Stop or resume this unreserved route without discarding its cursor.
     * An engaged host action completes before braking on the following segment.
     * Reserved agents require atomic Engine recovery with braking configured.
     * @param value true to brake, false to resume
     * @return this agent
     */
    public NavigationEngineAgent braking(boolean value) {
        requireOpen();
        engine.braking(index, generation, value);
        return this;
    }

    /** Configure automatic traffic reconsideration.
     * @param config arbitration limits
     * @return this */
    public NavigationEngineAgent traffic(TrafficConfig config) {
        requireOpen();
        engine.traffic(index, generation, Objects.requireNonNull(config));
        return this;
    }
    /** Configure traffic reconsideration through a chain.
     * @param configure settings
     * @return this */
    public NavigationEngineAgent traffic(Consumer<TrafficSetup> configure) {
        return traffic(TrafficConfig.configure(configure));
    }
    /** Last completed comparison, independent of active navigation failure/success.
     * @return diagnostics */
    public TrafficResult trafficStatus() {
        requireOpen();
        return engine.trafficStatus(index, generation);
    }

    /** Previews the installed native controller through physical rest, without changing it.
     * @param initial observed state
     * @param settings fixed-step preview configuration
     * @return timed occupancy or an explicit refusal */
    public MotionSchedule reservationTrajectory(MovementState initial, MotionScheduleConfig settings) {
        requireOpen();
        return engine.reservationTrajectory(
                index, generation, Objects.requireNonNull(initial), Objects.requireNonNull(settings));
    }
    /** Previews a reservation with fluent configuration.
     * @param initial observed state
     * @param configure preview settings
     * @return timed occupancy or refusal */
    public MotionSchedule reservationTrajectory(MovementState initial, Consumer<MotionScheduleSetup> configure) {
        return reservationTrajectory(initial, MotionScheduleConfig.configure(configure));
    }
    /** Attaches an execution gate. Rejection preserves the previous binding.
     * @param value reservation source and body configuration
     * @return this agent
     */
    public NavigationEngineAgent reservations(ReservationExecution value) {
        requireOpen();
        engine.reservations(index, generation, Objects.requireNonNull(value));
        return this;
    }
    /** Explicitly detaches the gate without releasing the reserved occupancy.
     * @return this agent
     */
    public NavigationEngineAgent withoutReservations() {
        requireOpen();
        engine.reservations(index, generation, null);
        return this;
    }
    /** Reads the last native gate result; requires an attached binding and an executed check.
     * Attachment and new requests clear the result; it is not an invented success before update.
     * @return result including a witnessed tube violation time when applicable
     */
    public ReservationConflict reservationExecutionStatus() {
        requireOpen();
        return engine.reservationExecutionStatus(index, generation);
    }

    void writeRecoveryIdentity(NavigationEngine owner, MemorySegment target) {
        requireOpen();
        if (engine != owner) throw new IllegalArgumentException("agent belongs to another engine");
        NativeEngineHandleCodec.writeEngineHandle(target, 0, index, generation);
    }

    private final NavigationEngine engine;
    private final int index;
    private final int generation;
    private final AtomicBoolean closed = new AtomicBoolean();

    NavigationEngineAgent(NavigationEngine engine, int index, int generation) {
        this.engine = engine;
        this.index = index;
        this.generation = generation;
    }

    /**
     * Plans and starts following a route.
     *
     * @param currentPosition observed host position
     * @param destination requested world-space destination
     * @return accepted request metadata
     */
    public NavigationEngineStart navigate(Vec3 currentPosition, Vec3 destination) {
        requireOpen();
        return engine.navigate(index, generation, currentPosition, destination);
    }

    /**
     * Plans on the native Engine worker pool without blocking the calling thread.
     * Rejected native submissions leave the previous navigation and its destinations intact.
     *
     * @param currentPosition observed host position
     * @param destination requested destination
     * @return owned asynchronous request
     */
    public NavigationEngineRequest navigateAsync(Vec3 currentPosition, Vec3 destination) {
        requireOpen();
        return engine.navigateAsync(index, generation, currentPosition, destination);
    }

    /**
     * Starts a lazily planned ordered route through every supplied destination.
     *
     * @param currentPosition observed host position
     * @param destinations non-empty ordered destination list
     * @return accepted first-segment request metadata
     */
    public NavigationEngineStart navigateThrough(Vec3 currentPosition, List<Vec3> destinations) {
        requireOpen();
        return engine.navigateThrough(index, generation, currentPosition, destinations);
    }

    /**
     * Appends a destination to the active ordered route.
     *
     * @param destination additional final destination
     */
    public void appendDestination(Vec3 destination) {
        requireOpen();
        engine.appendDestination(index, generation, destination);
    }

    /**
     * Plans and starts following a route with explicit query policy.
     *
     * @param query endpoints, clearance, algorithm and post-processing policy
     * @return accepted request metadata
     */
    public NavigationEngineStart navigate(PathQuery query) {
        requireOpen();
        return engine.navigate(index, generation, query);
    }

    /**
     * Advances following from the latest host-observed state.
     *
     * @param state observed position, derivatives and orientation
     * @param deltaTime positive elapsed seconds
     * @return motion intent and lifecycle state for this frame
     */
    public NavigationEngineFrame update(MovementState state, float deltaTime) {
        requireOpen();
        return engine.update(index, generation, state, deltaTime);
    }

    /**
     * Captures the installed route, follower cursor and external action clock without advancing this agent.
     * Reservations and queued destinations are not copied; the playback never replans.
     * @return independently owned playback; close after use
     */
    public NavigationPlayback snapshotPlayback() {
        requireOpen();
        return engine.snapshotPlayback(index, generation);
    }

    /**
     * Reads state without advancing the follower.
     *
     * @return current immutable frame snapshot
     */
    public NavigationEngineFrame status() {
        requireOpen();
        return engine.status(index, generation);
    }

    /**
     * Copies the current assembled route.
     *
     * @return independently owned path that the caller must close
     */
    public NavigationPath route() {
        requireOpen();
        return engine.route(index, generation);
    }

    /**
     * Captures the immutable motion plan for this agent's complete provider route.
     *
     * @return independently owned route plan that the caller must close
     */
    public MotionPlan motionPlan() {
        requireOpen();
        return engine.motionPlan(index, generation);
    }

    /**
     * Captures exact native action data without advancing execution or time.
     * @return empty unless this agent is awaiting external physical execution
     */
    public Optional<PendingNavigationAction> pendingAction() {
        requireOpen();
        return engine.pendingAction(this, index, generation);
    }

    /**
     * Queues one physical result. Next update validates the fresh landing observation.
     * Stale, duplicate and foreign acknowledgements are rejected by the native runtime.
     * @param action request previously captured for this agent
     * @param outcome observed physical result
     */
    public void completeAction(PendingNavigationAction action, NavigationActionOutcome outcome) {
        requireActionOwner(action);
        engine.completeAction(index, generation, action, outcome);
    }

    /**
     * Admits a pure host action proposal before advancing its clock or consuming its acknowledgement.
     * Apply proposed only when the returned movement is valid. Reservation rejection preserves the
     * execution. The host remains responsible for terrain collision and physical contact.
     * @param action current action captured from this agent
     * @param observed current physical state
     * @param proposed predicted physical state at the end of the tick
     * @param deltaTime simulation interval in seconds
     * @return lifecycle and admission result
     */
    public NavigationEngineFrame updateAction(
            PendingNavigationAction action, MovementState observed, MovementState proposed, float deltaTime) {
        requireActionOwner(action);
        return engine.updateAction(index, generation, action, observed, proposed, deltaTime);
    }

    private void requireActionOwner(PendingNavigationAction action) {
        requireOpen();
        if (Objects.requireNonNull(action, "action").agent() != this) {
            throw new IllegalArgumentException("action belongs to a different navigation agent");
        }
    }

    /** Attaches shared retained fine routing to future requests and replans.
     * @param routes native routing context
     * @return this agent */
    public NavigationEngineAgent incremental(DomainRoutes routes) {
        requireOpen();
        engine.incremental(index, generation, Objects.requireNonNull(routes));
        return this;
    }
    /** Configures a private retained context through a chain.
     * @param configure limits and strategy
     * @return this agent */
    public NavigationEngineAgent incremental(Consumer<IncrementalSetup> configure) {
        return incremental(IncrementalConfig.configure(configure));
    }
    /** Configures full-field goal repair with fine provider paths.
     * @param configure limits and strategy
     * @return this agent */
    public NavigationEngineAgent flowField(Consumer<IncrementalSetup> configure) {
        return flowField(IncrementalConfig.configure(configure));
    }
    /** Configures a private retained goal context.
     * @param config native limits and strategy
     * @return this agent */
    public NavigationEngineAgent incremental(IncrementalConfig config) {
        requireOpen();
        engine.incremental(index, generation, Objects.requireNonNull(config), false);
        return this;
    }
    /** Configures full-field repair with a value configuration.
     * @param config native limits and strategy
     * @return this agent */
    public NavigationEngineAgent flowField(IncrementalConfig config) {
        requireOpen();
        engine.incremental(index, generation, Objects.requireNonNull(config), true);
        return this;
    }
    /** Detaches retained routing from future requests and replans.
     * @return this agent */
    public NavigationEngineAgent clearIncremental() {
        requireOpen();
        engine.incremental(index, generation, null);
        return this;
    }

    /** Stops this agent and discards its remaining destinations; world maintenance continues. */
    public void cancel() {
        requireOpen();
        engine.cancel(index, generation);
    }

    /**
     * Reports whether this Java agent owner has been closed.
     *
     * @return {@code true} after close
     */
    public boolean isClosed() {
        return closed.get();
    }

    @Override
    public void close() {
        if (closed.compareAndSet(false, true) && !engine.isClosed()) {
            engine.destroyAgent(index, generation);
        }
    }

    private void requireOpen() {
        if (closed.get()) {
            throw new IllegalStateException("navigation engine agent is closed");
        }
    }
}
