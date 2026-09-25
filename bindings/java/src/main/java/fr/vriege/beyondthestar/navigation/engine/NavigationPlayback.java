package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.internal.NativeActionCodec;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.beyondthestar.navigation.engine.actions.PlaybackAction;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;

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
                var input = NativeMemory.structure(arena, NativeMemory.MOVEMENT_STATE_SIZE);
                var output = NativeMemory.structure(arena, NativeMemory.ENGINE_FRAME_SIZE);
                NativeMemory.writeMovementState(input, state);
                nativeFunctions().playbackUpdate(current, input, deltaTime, output);
                return NativeEngineFrames.read(output);
            }
        });
    }
    /** Reads the current lifecycle.
     * @return current frame without advancing the cursor
     */
    public NavigationEngineFrame status() {
        try (var arena = Arena.ofConfined()) {
            var output = NativeMemory.structure(arena, NativeMemory.ENGINE_FRAME_SIZE);
            nativeFunctions().playbackStatus(handle(), output);
            return NativeEngineFrames.read(output);
        }
    }
    /** Captures the retained route plan.
     * @return independently owned immutable motion plan
     */
    public MotionPlan motionPlan() {
        try (var arena = Arena.ofConfined()) {
            return new MotionPlan(nativeFunctions(), nativeFunctions().playbackMotionPlan(handle(), arena));
        }
    }
    /** Reads the external action request without advancing time.
     * @return captured external action, if one is waiting
     */
    public Optional<PlaybackAction> pendingAction() {
        try (var arena = Arena.ofConfined()) {
            return NativeActionCodec.readCapture(
                    nativeFunctions(),
                    nativeFunctions().playbackCaptureAction(handle(), arena),
                    arena,
                    (execution, request, segment, elapsed, timeout, traversal, support) -> new PlaybackAction(
                            this, execution, request, segment, elapsed, timeout, traversal, support));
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
                .playbackCompleteAction(
                        handle(),
                        action.executionId(),
                        action.requestId(),
                        Objects.requireNonNull(outcome, "outcome").nativeValue());
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().playbackDestroy(current);
    }
}
