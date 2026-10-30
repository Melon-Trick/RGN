package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.internal.motion.execution.NativeDrivenMotion;
import fr.vriege.rgn.internal.motion.schedule.NativeMovementPreparation;
import fr.vriege.rgn.internal.motion.trajectory.NativeSmoothingStrategy;
import fr.vriege.rgn.internal.motion.trajectory.NativeTrajectoryCodec;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.models.DrivenConfig;
import fr.vriege.rgn.navigation.models.DrivenMovement;
import fr.vriege.rgn.navigation.models.DrivenSchedule;
import fr.vriege.rgn.navigation.models.DrivenSetup;
import fr.vriege.rgn.navigation.models.DrivenState;
import fr.vriege.rgn.navigation.models.DrivenStepResult;
import fr.vriege.rgn.navigation.models.MotionModel;
import fr.vriege.rgn.navigation.models.ReservedDrivenMovement;
import fr.vriege.rgn.navigation.query.NavigationPath;
import fr.vriege.rgn.navigation.trajectory.MotionPlan;
import fr.vriege.rgn.navigation.trajectory.SmoothingConfig;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConfig;
import fr.vriege.rgn.navigation.world.NavigationVolume;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Stateful follower that converts navigation intent into host-engine kinematic commands.
 *
 * <p>The controller does not move an actor. On each simulation update the host supplies observed
 * position, velocity, acceleration and orientation; the native follower returns desired direction,
 * velocity, acceleration, jerk, orientation and a local target. This feedback design tolerates
 * collisions, external forces and imperfect actuators because the next command uses what actually
 * happened rather than integrating an assumed state internally.</p>
 *
 * <p>A controller is intended for one logical agent and should be updated serially. Assigning a new
 * path resets the active follower state. {@link #clear()} releases references to the active path and
 * volume but keeps the controller reusable.</p>
 */
@SuppressWarnings("exports")
public final class MovementController extends NativeResource {
    @SuppressWarnings("unused")
    private NavigationPath retainedPath;

    @SuppressWarnings("unused")
    private NavigationVolume retainedVolume;

    private MovementProgress latestProgress = initialProgress();

    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public MovementController(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /** Installs one continuous plan with independently retained native terrain constraints.
     * The input plan handle may be closed after this call. Composite/action plans are rejected.
     * @param plan immutable plan from this SDK instance
     * @throws NativeException if the plan is not executable by this controller
     */
    public void setMotionPlan(MotionPlan plan) {
        Objects.requireNonNull(plan);
        requireSameLibrary(plan);
        nativeFunctions().movement().movementSetMotionPlan(handle(), handleOf(plan));
        retainedPath = null;
        retainedVolume = null;
        latestProgress = initialProgress();
    }

    /** Prepares an initial controller using the caller's ordered authorized modes.
     * The shared step allowance, ledger and deadline cover every trial; no implicit
     * alternative, partial publication or change to this controller occurs.
     * @param state observed initial state
     * @param modes nonempty ordered authorized modes
     * @param schedule finite forecast settings and total command-attempt allowance
     * @param execution whole-call controls
     * @return owned diagnostic and, on success, initial controller/forecast
     */
    public PreparedMovement prepare(
            MovementState state,
            List<MovementPredictionMode> modes,
            MotionScheduleConfig schedule,
            ExecutionControl execution) {
        Objects.requireNonNull(state);
        Objects.requireNonNull(schedule);
        Objects.requireNonNull(execution);
        return withBorrowedHandle(owner ->
                NativeMovementPreparation.prepare(nativeFunctions(), owner, state, modes, schedule, execution));
    }
    /** Same explicit mode order with unrestricted whole-call controls.
     * @param state observed initial state
     * @param modes authorized modes
     * @param schedule finite forecast and cumulative step allowance
     * @return owned preparation */
    public PreparedMovement prepare(
            MovementState state, List<MovementPredictionMode> modes, MotionScheduleConfig schedule) {
        return prepare(state, modes, schedule, ExecutionControl.defaults());
    }

    void refreshNativeProgress() {
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_PROGRESS);
            nativeFunctions().movement().movementProgress(handle(), info);
            latestProgress = NativeControllerCodec.readMovementProgress(info);
        }
    }

    /** Captures independent progress for a retained continuous motion plan.
     * Shared terrain constraints must be immutable or thread-safe for concurrent prediction.
     * @return owned controller; close it independently
     * @throws NativeException with NOT_READY if no supported retained plan exists
     */
    public MovementController snapshot() {
        try (var arena = Arena.ofConfined()) {
            var copy = new MovementController(
                    nativeFunctions(), nativeFunctions().movement().movementSnapshot(handle(), arena));
            copy.retainedPath = retainedPath;
            copy.retainedVolume = retainedVolume;
            copy.latestProgress = latestProgress;
            return copy;
        }
    }

    /**
     * Follows the discrete points and speed recommendations of a path.
     *
     * <p>Use this lower-cost mode when a host locomotion system performs its own interpolation. For
     * curvature-aware continuous following, use {@link #setTrajectory(NavigationPath,
     * NavigationVolume, TrajectoryConfig)}.</p>
     * <p>Unsplit provider links and portal traversals require route execution and are rejected.
     * Rejection preserves this controller's current movement and retained source.</p>
     *
     * @param path open path created by the same SDK instance
     * @throws NullPointerException if {@code path} is null
     * @throws IllegalArgumentException if it belongs to another SDK instance
     * @throws IllegalStateException if this controller or the path is closed
     * @throws NativeException if the native follower rejects the path
     */
    public void setPath(NavigationPath path) {
        Objects.requireNonNull(path, "path");
        requireSameLibrary(path);
        nativeFunctions().movement().movementSetPath(handle(), handleOf(path));
        retainedPath = path;
        retainedVolume = null;
        latestProgress = initialProgress();
    }

    /**
     * Fits, validates and follows a continuous trajectory for the supplied path.
     *
     * <p>The trajectory is owned internally by the native controller. Java retains the source path
     * and volume for the assignment lifetime. Assign another route or call {@link #clear()} before
     * closing those resources.</p>
     *
     * @param path open discrete path
     * @param volume volume used for curve clearance validation
     * @param config trajectory fitting and repair limits
     * @throws NullPointerException if an argument is null
     * @throws IllegalArgumentException if a resource belongs to another SDK instance
     * @throws IllegalStateException if any resource is closed
     * @throws NativeException if fitting or assignment fails
     */
    public void setTrajectory(NavigationPath path, NavigationVolume volume, TrajectoryConfig config) {
        setTrajectory(path, volume, config, null);
    }
    /** Installs native fitting with optional comfort preferences.
     * @param path source route
     * @param volume collision volume
     * @param config fitting policy
     * @param smoothing preferences, or null for legacy rounded fitting
     */
    public void setTrajectory(
            NavigationPath path, NavigationVolume volume, TrajectoryConfig config, SmoothingConfig smoothing) {
        Objects.requireNonNull(path, "path");
        Objects.requireNonNull(volume, "volume");
        Objects.requireNonNull(config, "config");
        requireSameLibrary(path);
        requireSameLibrary(volume);
        try (NativeSmoothingStrategy strategy = new NativeSmoothingStrategy(nativeFunctions(), smoothing);
                Arena arena = Arena.ofConfined()) {
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_CONFIG);
            NativeTrajectoryCodec.writeTrajectoryConfig(nativeConfig, config);
            if (smoothing == null) {
                nativeFunctions()
                        .movement()
                        .movementSetTrajectory(handle(), handleOf(path), handleOf(volume), nativeConfig);
            } else {
                MemorySegment nativeSmoothing = arena.allocate(24, 4);
                NativeTrajectoryCodec.writeSmoothingConfig(nativeSmoothing, smoothing);
                strategy.invoke(() -> {
                    if (smoothing.strategy() == null)
                        nativeFunctions()
                                .movement()
                                .movementSetTrajectory(
                                        handle(), handleOf(path), handleOf(volume), nativeConfig, nativeSmoothing);
                    else
                        nativeFunctions()
                                .movement()
                                .movementSetTrajectoryCustom(
                                        handle(),
                                        handleOf(path),
                                        handleOf(volume),
                                        nativeConfig,
                                        nativeSmoothing,
                                        strategy.handle());
                    return null;
                });
            }
            retainedPath = path;
            retainedVolume = volume;
            latestProgress = initialProgress();
        }
    }

    /**
     * Produces the next kinematic command from the host's observed state.
     *
     * <p>{@code deltaTime} is measured in seconds and should match the host physics/navigation tick,
     * not an arbitrary render interpolation interval. The host should ignore vector fields when
     * {@link MovementCommand#valid()} is false. A command whose
     * {@link MovementCommand#reachedPathEnd()} is true may still contain a final target useful for
     * braking or alignment.</p>
     *
     * <p>If tracking loses a visible target inside retained support, the native controller may
     * return a certified brake or hold under the same physical limits. That command does not
     * declare arrival or change {@link #isBraking()}; {@link #progress()} continues to diagnose
     * a blocked route. An unsafe brake or hold is still refused.</p>
     *
     * @param state latest measured physical state of the controlled actor
     * @param deltaTime positive time since the previous controller update, in seconds
     * @return immutable desired command for this update
     * @throws NullPointerException if {@code state} is null
     * @throws IllegalArgumentException if {@code deltaTime} is zero, negative or NaN
     * @throws IllegalStateException if this controller is closed
     * @throws NativeException if no valid update can be produced
     */
    public MovementCommand update(MovementState state, float deltaTime) {
        Objects.requireNonNull(state, "state");
        if (!Float.isFinite(deltaTime) || !(deltaTime > 0.0F)) {
            throw new IllegalArgumentException("deltaTime must be positive");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeState = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            MemorySegment command = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_COMMAND);
            MemorySegment progress = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_PROGRESS);
            NativeControllerCodec.writeMovementState(nativeState, state);
            nativeFunctions().movement().movementUpdate(handle(), nativeState, deltaTime, command);
            nativeFunctions().movement().movementProgress(handle(), progress);
            latestProgress = NativeControllerCodec.readMovementProgress(progress);
            return NativeControllerCodec.readMovementCommand(command, 0);
        }
    }

    /** Same controller step with producer facts from that single native call.
     * The receipt grants no host authority and has no fabricated constraint stamp.
     * @param model pure model
     * @param state actual observation
     * @param dt fixed step
     * @param config physical settings
     * @return original proposal with optional producer facts */
    public DrivenStepResult<DrivenMovement> driveWithReceipt(
            MotionModel model, DrivenState state, float dt, DrivenConfig config) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, model), handles -> {
            var result = NativeDrivenMotion.stepWithReceipt(
                    nativeFunctions(), handles.get(0), handles.get(1), config, state, dt);
            refreshProgress();
            return result;
        });
    }

    /** Fluent form of the same single call.
     * @param model pure model
     * @param state actual observation
     * @param dt fixed step
     * @param configure physical settings
     * @return proposal and facts */
    public DrivenStepResult<DrivenMovement> driveWithReceipt(
            MotionModel model, DrivenState state, float dt, Consumer<DrivenSetup> configure) {
        return driveWithReceipt(model, state, dt, DrivenConfig.configure(configure));
    }

    /** Reserved controller step and its optional native producer facts.
     * @param model pure model
     * @param state actual observation
     * @param dt fixed step
     * @param config physical settings
     * @param execution reservation binding
     * @return original admission result and facts, absent on refusal */
    public DrivenStepResult<ReservedDrivenMovement> reservedDriveWithReceipt(
            MotionModel model, DrivenState state, float dt, DrivenConfig config, ReservationExecution execution) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, model, execution.table()), handles -> {
            var result = NativeDrivenMotion.reservedStepWithReceipt(
                    nativeFunctions(), handles.get(0), handles.get(1), config, state, dt, execution, handles.get(2));
            refreshProgress();
            return result;
        });
    }

    /** Fluent reserved step.
     * @param model pure model
     * @param state actual observation
     * @param dt fixed step
     * @param configure physical settings
     * @param execution reservation binding
     * @return admission result and facts */
    public DrivenStepResult<ReservedDrivenMovement> reservedDriveWithReceipt(
            MotionModel model,
            DrivenState state,
            float dt,
            Consumer<DrivenSetup> configure,
            ReservationExecution execution) {
        return reservedDriveWithReceipt(model, state, dt, DrivenConfig.configure(configure), execution);
    }

    /** Integrates a physical proposal with the retained controller and stateless model.
     * @param model physical model
     * @param state complete observation
     * @param dt fixed step
     * @param config actuator and parking policy
     * @return proposal, without moving a body */
    public DrivenMovement drive(MotionModel model, DrivenState state, float dt, DrivenConfig config) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, model), handles -> {
            var result = NativeDrivenMotion.step(nativeFunctions(), handles.get(0), handles.get(1), config, state, dt);
            refreshProgress();
            return result;
        });
    }
    /** Applies the configured physical execution policy.
     * @param model physical model
     * @param state observation
     * @param dt fixed step
     * @param configure callback-local policy
     * @return physical proposal */
    public DrivenMovement drive(MotionModel model, DrivenState state, float dt, Consumer<DrivenSetup> configure) {
        return drive(model, state, dt, DrivenConfig.configure(configure));
    }
    /** Pure preview preserving this controller's progress.
     * @param model physical model
     * @param state complete observation
     * @param config physical policy
     * @param schedule timing and quotas
     * @return complete forecast or explicit refusal */
    public DrivenSchedule drivenSchedule(
            MotionModel model, DrivenState state, DrivenConfig config, MotionScheduleConfig schedule) {
        return NativeResource.borrowAll(
                nativeFunctions(),
                List.of(this, model),
                handles -> NativeDrivenMotion.schedule(
                        nativeFunctions(), handles.get(0), handles.get(1), config, state, schedule));
    }
    /** Applies the configured physical execution policy.
     * @param model physical model
     * @param state observation
     * @param configure physical settings
     * @param schedule timing and quotas
     * @return complete forecast or explicit refusal */
    public DrivenSchedule drivenSchedule(
            MotionModel model, DrivenState state, Consumer<DrivenSetup> configure, MotionScheduleConfig schedule) {
        return drivenSchedule(model, state, DrivenConfig.configure(configure), schedule);
    }
    /** Certifies the actual model step against its reserved tube before proposing movement.
     * @param model physical model
     * @param state observation
     * @param dt fixed step
     * @param config policy
     * @param execution reservation binding
     * @return admission and physical proposal */
    public ReservedDrivenMovement reservedDrive(
            MotionModel model, DrivenState state, float dt, DrivenConfig config, ReservationExecution execution) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, model, execution.table()), handles -> {
            var result = NativeDrivenMotion.reservedStep(
                    nativeFunctions(), handles.get(0), handles.get(1), config, state, dt, execution, handles.get(2));
            refreshProgress();
            return result;
        });
    }
    /** Applies the configured physical execution policy.
     * @param model physical model
     * @param state observation
     * @param dt fixed step
     * @param configure physical settings
     * @param execution reservation binding
     * @return admission */
    public ReservedDrivenMovement reservedDrive(
            MotionModel model,
            DrivenState state,
            float dt,
            Consumer<DrivenSetup> configure,
            ReservationExecution execution) {
        return reservedDrive(model, state, dt, DrivenConfig.configure(configure), execution);
    }

    private void refreshProgress() {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_PROGRESS);
            nativeFunctions().movement().movementProgress(handle(), output);
            latestProgress = NativeControllerCodec.readMovementProgress(output);
        }
    }

    /**
     * Returns the native controller's latest route-progress classification.
     *
     * <p>The snapshot is updated by {@link #update(MovementState, float)}. It deliberately contains
     * no Minecraft- or host-specific collision policy: integrations combine this generic signal
     * with their own executable-corridor and actuator diagnostics.</p>
     *
     * @return latest immutable native progress snapshot
     * @throws IllegalStateException if this controller is closed
     */
    public MovementProgress progress() {
        handle();
        return latestProgress;
    }

    /**
     * Clears the active route while preserving this controller's agent configuration.
     *
     * <p>After this method succeeds, paths/volumes previously assigned to the controller may be
     * closed independently. A later call to {@link #setPath(NavigationPath)} or
     * {@link #setTrajectory(NavigationPath, NavigationVolume, TrajectoryConfig)} reuses the native
     * controller.</p>
     *
     * @throws IllegalStateException if this controller is closed
     */
    public void clear() {
        nativeFunctions().movement().movementClear(handle());
        retainedPath = null;
        retainedVolume = null;
        latestProgress = initialProgress();
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().movement().movementDestroy(current);
    }

    @Override
    protected void afterClose() {
        retainedPath = null;
        retainedVolume = null;
        latestProgress = initialProgress();
    }

    private static MovementProgress initialProgress() {
        return new MovementProgress(MovementProgressStatus.PROGRESSING, 0L, 0.0F, 0.0F);
    }
    /** Requests bounded braking while retaining the route and its cursor.
     * Admit a matching reservation before executing this changed motion.
     * @param value true to brake, false to resume
     * @return this controller */
    public MovementController braking(boolean value) {
        nativeFunctions().movement().movementSetBraking(handle(), value);
        return this;
    }

    /** Reports the native controller's requested motion mode.
     * @return true while braking or holding the resulting stop */
    public boolean isBraking() {
        return nativeFunctions().movement().movementGetBraking(handle());
    }
}
