package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeMotionSchedules;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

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
                var out = NativeMemory.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                nativeFunctions().actionTrajectorySample(value, seconds, out);
                return NativeMotionSchedules.readState(out);
            }
        });
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().actionTrajectoryDestroy(handle);
    }
}
