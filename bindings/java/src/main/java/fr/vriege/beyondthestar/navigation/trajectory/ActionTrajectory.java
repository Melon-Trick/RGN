package fr.vriege.beyondthestar.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservation;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleConfig;
import fr.vriege.beyondthestar.navigation.coordination.MotionScheduleSetup;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;
import java.util.function.Consumer;

/** Immutable native action curve; sampling never triggers a live action or certifies collision/contact. */
@SuppressWarnings("exports")
public final class ActionTrajectory extends NativeResource {
    private final float duration;
    /** Infrastructure constructor.
     * @param functions ABI owner
     * @param handle owned curve
     * @param duration curve duration
     * @hidden */
    public ActionTrajectory(NativeFunctions functions, MemorySegment handle, float duration) {
        super(functions, handle);
        this.duration = duration;
    }
    /** Returns the native duration.
     * @return seconds */
    public float durationSeconds() {
        return duration;
    }
    /** Evaluates position and derivatives. Endpoint velocity is pre-contact, not an implicit stop.
     * @param seconds within [0,durationSeconds()]
     * @return native kinematic sample, with unknown support */
    public MovementState sample(float seconds) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var out = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                nativeFunctions().actions().actionTrajectorySample(value, seconds, out);
                return NativeMotionSchedules.readState(out);
            }
        });
    }

    /** Advances a pure local clock. The caller keeps its previous clock if the proposal is rejected.
     * @param elapsedSeconds current local clock
     * @param deltaTime simulation tick
     * @return proposed sample and clamped clock */
    public ActionStep advance(float elapsedSeconds, float deltaTime) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var out = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                var next = arena.allocate(JAVA_FLOAT);
                nativeFunctions().actions().actionTrajectoryAdvance(value, elapsedSeconds, deltaTime, out, next);
                float seconds = next.get(JAVA_FLOAT, 0);
                return new ActionStep(NativeMotionSchedules.readState(out), seconds, seconds == duration);
            }
        });
    }

    /** Checks a proposed action tick against its reservation from the actual observed pose.
     * Refusal leaves the caller's local clock unchanged; airborne recovery remains the host's duty.
     * @param elapsedSeconds local playback clock
     * @param observed actual body state
     * @param deltaTime simulation tick
     * @param execution enclosing sphere and reservation binding
     * @return admitted proposal, or a refusal with no step */
    public ReservedActionStep advanceReserved(
            float elapsedSeconds, MovementState observed, float deltaTime, ReservationExecution execution) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, execution.table()), handles -> {
            try (var arena = Arena.ofConfined()) {
                var input = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                NativeControllerCodec.writeMovementState(input, observed);
                var offset = arena.allocate(NativeAbi.Size.VEC3, 4);
                NativeGeometry.writeVec3(offset, 0, execution.centerOffset());
                var output = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                var next = arena.allocate(JAVA_FLOAT);
                var conflict = NativeStructures.structure(arena, NativeAbi.ReservationConflict.SIZE);
                nativeFunctions()
                        .actions()
                        .actionTrajectoryReservedStep(
                                handles.get(0),
                                elapsedSeconds,
                                handles.get(1),
                                execution.revision(),
                                execution.identity(),
                                execution.radius(),
                                offset,
                                input,
                                deltaTime,
                                output,
                                next,
                                conflict);
                var result = NativeReservation.readConflict(conflict);
                var step = result.status() == ReservationStatus.SUCCESS
                        ? Optional.of(new ActionStep(
                                NativeMotionSchedules.readState(output),
                                next.get(JAVA_FLOAT, 0),
                                next.get(JAVA_FLOAT, 0) == duration))
                        : Optional.<ActionStep>empty();
                return new ReservedActionStep(result, step);
            }
        });
    }

    /** Previews tick displacements without changing the action or acknowledging completion.
     * A moving endpoint requires hold(0); contact and continuation must be supplied separately.
     * @param elapsedSeconds current local clock
     * @param config bounded sampling and optional dwell
     * @return native points, terminal state and status */
    public MotionSchedule schedule(float elapsedSeconds, MotionScheduleConfig config) {
        return withBorrowedHandle(
                value -> NativeMotionSchedules.actionPreview(nativeFunctions(), value, elapsedSeconds, config));
    }

    /** Configures an action preview fluently, initially with no goal dwell.
     * @param elapsedSeconds current local clock
     * @param configure settings changes
     * @return native preview */
    public MotionSchedule schedule(float elapsedSeconds, Consumer<MotionScheduleSetup> configure) {
        return schedule(elapsedSeconds, MotionScheduleConfig.configure(setup -> {
            setup.hold(0);
            configure.accept(setup);
        }));
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().actions().actionTrajectoryDestroy(handle);
    }
}
