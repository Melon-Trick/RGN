package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.playback.NativePlaybackSchedule;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.motion.action.NativeActionCodec;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleSetup;
import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictor;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.beyondthestar.navigation.engine.actions.PlaybackAction;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Consumer;

/** Isolated native follower and external-action cursor. Host observations drive execution.
 * Does not move bodies, run host action callbacks, replan or advance the originating agent.
 * The captured route survives closure of its engine; terrain revision checks remain active.
 * Serialize calls and close after use. Reservations and destination queues are excluded.
 */
public final class NavigationPlayback extends NativeResource {
    NavigationPlayback(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Advances only this playback.
     * @param state predicted host observation
     * @param deltaTime positive elapsed seconds
     * @return native motion intent and lifecycle
     */
    public NavigationEngineFrame update(MovementState state, float deltaTime) {
        Objects.requireNonNull(state, "state");
        return withBorrowedHandle(current -> {
            try (var arena = Arena.ofConfined()) {
                var input = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                var output = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_FRAME);
                NativeControllerCodec.writeMovementState(input, state);
                nativeFunctions().playback().playbackUpdate(current, input, deltaTime, output);
                return NativeEngineFrames.read(output);
            }
        });
    }
    /** Reads the current lifecycle.
     * @return current frame without advancing the cursor
     */
    public NavigationEngineFrame status() {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_FRAME);
            nativeFunctions().playback().playbackStatus(handle(), output);
            return NativeEngineFrames.read(output);
        }
    }
    /** Captures the retained route plan.
     * @return independently owned immutable motion plan
     */
    public MotionPlan motionPlan() {
        try (var arena = Arena.ofConfined()) {
            return new MotionPlan(
                    nativeFunctions(), nativeFunctions().playback().playbackMotionPlan(handle(), arena));
        }
    }
    /** Reads the external action request without advancing time.
     * @return captured external action, if one is waiting
     */
    public Optional<PlaybackAction> pendingAction() {
        try (var arena = Arena.ofConfined()) {
            return NativeActionCodec.readCapture(
                    nativeFunctions(),
                    nativeFunctions().playback().playbackCaptureAction(handle(), arena),
                    arena,
                    (execution, request, segment, elapsed, timeout, traversal, support, braking) -> new PlaybackAction(
                            this, execution, request, segment, elapsed, timeout, traversal, support, braking));
        }
    }
    /** Queues a result; the next observation validates the landing.
     * @param action request captured from this playback
     * @param outcome proposed result
     */
    public void completeAction(PlaybackAction action, NavigationActionOutcome outcome) {
        if (Objects.requireNonNull(action, "action").playback() != this)
            throw new IllegalArgumentException("action belongs to another playback");
        nativeFunctions()
                .playback()
                .playbackCompleteAction(
                        handle(),
                        action.executionId(),
                        action.requestId(),
                        Objects.requireNonNull(outcome, "outcome").nativeValue());
    }

    /** Forecasts the complete route without changing this cursor. Actions use a pure host model.
     * Continuous segments use native kinematic integration. Braking across actions is refused.
     * @param initial current physical observation
     * @param settings fixed step, work bound and final dwell
     * @param actions collision/contact predictor, or null to refuse actions
     * @return complete native schedule or explicit refusal without partial points
     */
    public MotionSchedule schedule(MovementState initial, MotionScheduleConfig settings, ActionPredictor actions) {
        Objects.requireNonNull(initial, "initial");
        Objects.requireNonNull(settings, "settings");
        return withBorrowedHandle(
                current -> NativePlaybackSchedule.preview(nativeFunctions(), current, initial, settings, actions));
    }
    /** Fluent complete-route preview; callbacks must not mutate this playback or live bodies.
     * @param initial physical observation
     * @param configure timing and bounds
     * @param actions pure action model, or null
     * @return native schedule
     */
    public MotionSchedule schedule(
            MovementState initial, Consumer<MotionScheduleSetup> configure, ActionPredictor actions) {
        return schedule(initial, MotionScheduleConfig.configure(configure), actions);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().playback().playbackDestroy(current);
    }
}
